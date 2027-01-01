#include "render/face_clip.h"

#include "core.h"
#include "guest_call.h"
#include "r3000.h"
#include "render/screen_window.h"
#include "render/view_corner.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

namespace spider::render {
namespace {

constexpr std::string_view owner = "Spider face clip";

// A face record: flags with its length in words at bit 18, vertex indices, colours, texels.
constexpr std::uint32_t triangleFlag = 0x10u;
constexpr std::uint32_t texturedFlags = 3u;
constexpr std::uint32_t colouredFlag = 0x800u;
constexpr unsigned lengthShift = 18u;
constexpr std::uint32_t screenCodes = 0x3Fu;
constexpr std::uint32_t frameSize = 0x68u;
// Retail's edges at a focal length of 276: half-widths of 256 and 120.
constexpr float focal = 276.0F;
constexpr float halfHeight = 120.0F;
constexpr int retailHalfWidth = 256;

int half(std::uint32_t word) {
  return static_cast<std::int16_t>(word & 0xFFFFu);
}

float channel(std::uint32_t word, unsigned index) {
  return static_cast<float>((word >> (8u * index)) & 0xFFu);
}

// A corner of a cut polygon.
struct ClipVertex {
  ViewCorner view;
  std::array<float, 3> colour{};
};
using Polygon = std::vector<ClipVertex>;

// `from` moved `part` of the way to `to`.
ClipVertex between(const ClipVertex &from, const ClipVertex &to, float part) {
  ClipVertex result = from;
  for (float ViewCorner::*value :
       {&ViewCorner::x, &ViewCorner::y, &ViewCorner::z, &ViewCorner::u, &ViewCorner::v}) {
    result.view.*value += (to.view.*value - from.view.*value) * part;
  }
  for (std::size_t at = 0; at < result.colour.size(); ++at) {
    result.colour[at] += (to.colour[at] - from.colour[at]) * part;
  }
  return result;
}

struct Face {
  std::uint32_t at;
  std::uint32_t flags;
  [[nodiscard]] bool has(std::uint32_t bits) const {
    return (flags & bits) != 0u;
  }
  [[nodiscard]] std::size_t corners() const {
    return has(triangleFlag) ? 3u : 4u;
  }
  // The record's vertex at the outline's place: a quad's last two are stored the other way round.
  [[nodiscard]] std::uint32_t stored(std::size_t corner) const {
    return static_cast<std::uint32_t>(has(triangleFlag) || corner < 2u ? corner : 5u - corner);
  }
};

struct Plane {
  // Inside is x * alongX + y * alongY + z * alongZ >= from.
  float alongX;
  float alongY;
  float alongZ;
  float from;

  [[nodiscard]] float inside(const ClipVertex &vertex) const {
    return (vertex.view.x * alongX) + (vertex.view.y * alongY) + (vertex.view.z * alongZ) - from;
  }

  // The part of `polygon` inside; empty when none is.
  [[nodiscard]] Polygon clip(const Polygon &polygon) const {
    Polygon kept;
    for (std::size_t at = 0; at < polygon.size(); ++at) {
      const ClipVertex &here = polygon[at];
      const ClipVertex &next = polygon[(at + 1u) % polygon.size()];
      const float hereIn = inside(here);
      const float nextIn = inside(next);
      if (hereIn >= 0.0F) {
        kept.push_back(here);
      }
      if ((hereIn < 0.0F) != (nextIn < 0.0F)) {
        kept.push_back(between(here, next, hereIn / (hereIn - nextIn)));
      }
    }
    return kept;
  }
};

// A cut polygon's triangles and quads in 4 by 4 pieces, each a face of its own for the plain face
// writer (Spider-Man 1 0x80079574, 0x80079DB8), which sorts every piece by its own depth.
class PieceWriter {
public:
  PieceWriter(Core &core, const ScreenLayout &layout, const Face &face)
      : core_(core), layout_(layout), face_(face), projection_(Projection::read(core)),
        projected_(core.mem_r32(layout.projectedVertices)),
        views_(core.mem_r32(layout.viewVertices)),
        faces_(core.r[psx::cpu::kSp] - frame + arguments),
        colours_(faces_ + (pieces * recordBytes)) {}

  void write(const Polygon &polygon) {
    const std::size_t corners = polygon.size();
    // Quads from the first corner on, a triangle first or last where the count is odd.
    switch (corners) {
    case 3:
      triangle(polygon[0], polygon[1], polygon[2]);
      break;
    case 5:
      triangle(polygon[0], polygon[1], polygon[2]);
      quad(polygon[0], polygon[2], polygon[4], polygon[3]);
      break;
    default:
      for (std::size_t at = 1; at + 2u < corners; at += 2u) {
        quad(polygon[0], polygon[at], polygon[at + 2u], polygon[at + 1u]);
      }
      if (corners % 2u != 0u) {
        triangle(polygon[0], polygon[corners - 2u], polygon[corners - 1u]);
      }
      break;
    }
  }

private:
  static constexpr std::uint32_t cells = 4u;
  static constexpr std::uint32_t pieces = cells * cells;
  static constexpr std::uint32_t recordBytes = 0x20u;
  static constexpr std::uint32_t mostVertices = (cells + 1u) * (cells + 1u);
  static constexpr std::uint32_t arguments = 0x20u;
  static constexpr std::uint32_t frame =
      (arguments + (pieces * recordBytes) + (mostVertices * 4u) + 7u) & ~7u;
  // The pieces' vertices are the last of the projected ones.
  static constexpr std::uint32_t firstVertex = 0xDCu;
  // A piece is never cut or split again.
  static constexpr std::uint32_t keptFlags = 0xEFEFu;
  static constexpr std::uint32_t recordLength = (recordBytes / 4u) << lengthShift;
  static constexpr std::uint32_t anywhere = 0xFF00u;

  void triangle(const ClipVertex &a, const ClipVertex &b, const ClipVertex &c) {
    const auto at = [](std::uint32_t row, std::uint32_t along) {
      return (row * (row + 1u) / 2u) + along;
    };
    std::uint32_t piece = 0;
    for (std::uint32_t row = 0; row <= cells; ++row) {
      const float down = static_cast<float>(row) / cells;
      const ClipVertex left = between(a, b, down);
      const ClipVertex right = between(a, c, down);
      for (std::uint32_t along = 0; along <= row; ++along) {
        const float part = row == 0u ? 0.0F : static_cast<float>(along) / static_cast<float>(row);
        vertex(at(row, along), between(left, right, part));
      }
    }
    for (std::uint32_t row = 0; row < cells; ++row) {
      for (std::uint32_t along = 0; along <= row; ++along) {
        const std::uint32_t here = at(row, along);
        const std::uint32_t below = at(row + 1u, along);
        record(piece++, {here, below, below + 1u, below + 1u}, true);
        if (along < row) {
          record(piece++, {here, below + 1u, here + 1u, here + 1u}, true);
        }
      }
    }
    std::array<std::array<std::uint32_t, cells + 1u>, 3> edges{};
    for (std::uint32_t step = 0; step <= cells; ++step) {
      edges[0][step] = at(step, 0u);
      edges[1][step] = at(cells, step);
      edges[2][step] = at(cells - step, cells - step);
    }
    seal(edges);
    draw();
  }

  // `c` and `d` lie across from `a` and `b`.
  void quad(const ClipVertex &a, const ClipVertex &b, const ClipVertex &c, const ClipVertex &d) {
    constexpr std::uint32_t row = cells + 1u;
    for (std::uint32_t at = 0; at < mostVertices; ++at) {
      const float down = static_cast<float>(at / row) / cells;
      const float along = static_cast<float>(at % row) / cells;
      vertex(at, between(between(a, c, down), between(b, d, down), along));
    }
    for (std::uint32_t piece = 0; piece < pieces; ++piece) {
      const std::uint32_t here = ((piece / cells) * row) + (piece % cells);
      record(piece, {here, here + 1u, here + row, here + row + 1u}, false);
    }
    std::array<std::array<std::uint32_t, cells + 1u>, 4> edges{};
    for (std::uint32_t step = 0; step <= cells; ++step) {
      edges[0][step] = step;
      edges[1][step] = (step * row) + cells;
      edges[2][step] = (cells * row) + cells - step;
      edges[3][step] = (cells - step) * row;
    }
    seal(edges);
    draw();
  }

  // Each inner vertex of the outline stepped one pixel outward, as retail's seals do for a split
  // face: the neighbour across an edge has no vertex there. `edges` go once around.
  template <std::size_t N>
  void seal(const std::array<std::array<std::uint32_t, cells + 1u>, N> &edges) {
    float area = 0.0F;
    for (const auto &edge : edges) {
      const GtePlace &from = places_[edge.front()];
      const GtePlace &to = places_[edge.back()];
      area += (from.x * to.y) - (to.x * from.y);
    }
    const float turn = area < 0.0F ? -1.0F : 1.0F;
    for (const auto &edge : edges) {
      const GtePlace &from = places_[edge.front()];
      const GtePlace &to = places_[edge.back()];
      const float outX = to.y < from.y ? -turn : turn;
      const float outY = to.x < from.x ? turn : -turn;
      for (std::uint32_t step = 1; step < cells; ++step) {
        GtePlace place = places_[edge[step]];
        const Pixel stepped{.x = std::floor(place.x) + outX, .y = std::floor(place.y) + outY};
        place.x += edgeCover * outX;
        place.y += edgeCover * outY;
        project(edge[step], stepped, place);
      }
    }
  }

  static std::uint32_t whole(float value) {
    return static_cast<std::uint32_t>(std::lround(value)) & 0xFFFFu;
  }

  struct Pixel {
    float x;
    float y;
  };

  // The projected vertex's word at `pixel`, its exact place noted.
  void project(std::uint32_t index, const Pixel &pixel, const GtePlace &place) {
    const std::uint32_t at = projected_ + ((firstVertex + index) * 8u);
    const std::uint32_t word = whole(pixel.x) | (whole(pixel.y) << 16);
    core_.mem_w32(at, word);
    core_.vertexPlaces.note(at, word, {.place = place, .site = sites_[index]});
  }

  void vertex(std::uint32_t index, const ClipVertex &vertex) {
    const ViewCorner &view = vertex.view;
    const std::uint32_t at = (firstVertex + index) * 8u;
    core_.mem_w32(views_ + at, whole(view.x) | (whole(view.y) << 16));
    core_.mem_w32(views_ + at + 4u, 0u);
    GtePlace place = view.noted.place;
    place.x = projection_.centreX + (projection_.focal * view.x / view.z);
    place.y = projection_.centreY + (projection_.focal * view.y / view.z);
    place.z = view.z;
    place.placed = 1u;
    texels_[index] = 0u;
    if (face_.has(texturedFlags)) {
      const float u = std::clamp(view.u, 0.0F, 255.0F);
      const float v = std::clamp(view.v, 0.0F, 255.0F);
      const auto wholeU = static_cast<std::uint32_t>(u);
      const auto wholeV = static_cast<std::uint32_t>(v);
      place.u = u - static_cast<float>(wholeU);
      place.v = v - static_cast<float>(wholeV);
      texels_[index] = wholeU | (wholeV << 8);
    }
    // The GTE cuts a place down to its pixel; a rounded word leaves a gap to an uncut neighbour.
    places_[index] = place;
    sites_[index] = view.noted.site;
    project(index, {.x = std::floor(place.x), .y = std::floor(place.y)}, place);
    core_.mem_w32(projected_ + at + 4u, whole(view.z) | (anywhere << 16));
    if (face_.has(colouredFlag)) {
      core_.mem_w32(colours_ + (index * 4u),
                    whole(vertex.colour[0]) | (whole(vertex.colour[1]) << 8) |
                        (whole(vertex.colour[2]) << 16));
    }
  }

  void record(std::uint32_t piece, const std::array<std::uint32_t, 4> &corners, bool triangle) {
    const std::uint32_t at = faces_ + (piece * recordBytes);
    const std::uint32_t indices =
        corners[0] | (corners[1] << 8) | (corners[2] << 16) | (corners[3] << 24);
    const auto kept = [&](std::uint32_t offset) {
      return core_.mem_r32(face_.at + offset);
    };
    core_.mem_w32(at, (face_.flags & keptFlags) | recordLength | (triangle ? triangleFlag : 0u));
    core_.mem_w32(at + 4u, indices + (firstVertex * 0x01010101u));
    core_.mem_w32(at + 8u, face_.has(colouredFlag) ? indices : kept(8u));
    core_.mem_w32(at + 0xCu, kept(0xCu));
    core_.mem_w32(at + 0x10u, texels_[corners[0]] | (kept(0x10u) & 0xFFFF0000u));
    core_.mem_w32(at + 0x14u, texels_[corners[1]] | (kept(0x14u) & 0xFFFF0000u));
    core_.mem_w32(at + 0x18u, texels_[corners[2]] | (texels_[corners[3]] << 16));
    core_.mem_w32(at + 0x1Cu, kept(0x1Cu));
  }

  void draw() {
    const std::uint32_t colours = core_.mem_r32(layout_.colourTable);
    if (face_.has(colouredFlag)) {
      core_.mem_w32(layout_.colourTable, colours_);
    }
    core_.r[psx::cpu::kSp] -= frame;
    psx::cpu::callGuestNow(core_, owner, layout_.writeFaces, faces_, 0u, pieces);
    core_.r[psx::cpu::kSp] += frame;
    core_.mem_w32(layout_.colourTable, colours);
  }

  Core &core_;
  const ScreenLayout &layout_;
  const Face &face_;
  Projection projection_;
  std::uint32_t projected_;
  std::uint32_t views_;
  std::uint32_t faces_;
  std::uint32_t colours_;
  std::array<std::uint32_t, mostVertices> texels_{};
  std::array<GtePlace, mostVertices> places_{};
  std::array<std::uint32_t, mostVertices> sites_{};
};

class ClippedList {
public:
  ClippedList(Core &core, const ScreenLayout &layout)
      : core_(core), layout_(layout), face_(core.r[psx::cpu::kA1]),
        vertices_(core.r[psx::cpu::kA2]), count_(core.r[psx::cpu::kA3]),
        projected_(core.mem_r32(layout.projectedVertices)),
        views_(core.mem_r32(layout.viewVertices)) {
    const std::uint32_t window = core.mem_r32(layout.screenWindow);
    const auto halfWidth = static_cast<float>(retailHalfWidth + ScreenBounds::margin(core));
    const auto nearest = static_cast<float>(core.mem_r16(window + 8u));
    tooNear_ = static_cast<float>(core.mem_r16(window + 0xEu) >> 1);
    planes_ = {{{.alongX = 0.0F, .alongY = 0.0F, .alongZ = 1.0F, .from = nearest},
                {.alongX = -focal, .alongY = 0.0F, .alongZ = halfWidth, .from = 0.0F},
                {.alongX = focal, .alongY = 0.0F, .alongZ = halfWidth, .from = 0.0F},
                {.alongX = 0.0F, .alongY = -focal, .alongZ = halfHeight, .from = 0.0F},
                {.alongX = 0.0F, .alongY = focal, .alongZ = halfHeight, .from = 0.0F}}};
  }

  void write() {
    std::uint32_t batch = face_;
    std::uint32_t batched = 0;
    for (std::uint32_t index = 0; index < count_; ++index) {
      const Face face{.at = face_, .flags = core_.mem_r32(face_)};
      face_ += (face.flags >> lengthShift) * 4u;
      // Retail cuts only the faces a level flags (0x80) and no floor; the others it drops, or draws
      // with their nearest corners out of place.
      const std::optional<Polygon> polygon = clip(face);
      if (!polygon) {
        ++batched;
        continue;
      }
      writeBatch(batch, batched);
      if (!polygon->empty()) {
        setFogColour();
        PieceWriter(core_, layout_, face).write(*polygon);
      }
      batch = face_;
      batched = 0;
    }
    writeBatch(batch, batched);
  }

private:
  [[nodiscard]] bool anyNear(const Polygon &polygon) const {
    return std::ranges::any_of(polygon, [&](const ClipVertex &v) {
      return v.view.z <= tooNear_;
    });
  }

  // What the planes leave of the face, or no value where the plain writer takes it whole.
  [[nodiscard]] std::optional<Polygon> clip(const Face &face) {
    Polygon polygon;
    std::uint32_t codes = screenCodes;
    const Projection projection = Projection::read(core_);
    for (std::size_t corner = 0; corner < face.corners(); ++corner) {
      const std::uint32_t stored = face.stored(corner);
      const std::uint32_t vertex = core_.mem_r8(face.at + 4u + stored) * 8u;
      codes &= core_.mem_r16(projected_ + vertex + 6u);
      const std::optional<ViewCorner> view =
          ViewCorner::read(core_, projection, projected_ + vertex, views_ + vertex);
      ClipVertex read;
      if (view) {
        read.view = *view;
      } else {
        read.view.x = static_cast<float>(half(core_.mem_r16(views_ + vertex)));
        read.view.y = static_cast<float>(half(core_.mem_r16(views_ + vertex + 2u)));
        read.view.z = static_cast<float>(half(core_.mem_r16(projected_ + vertex + 4u)));
      }
      if (face.has(colouredFlag)) {
        const std::uint32_t colour = core_.mem_r32(core_.mem_r32(layout_.colourTable) +
                                                   (core_.mem_r8(face.at + 8u + stored) * 4u));
        read.colour = {channel(colour, 0u), channel(colour, 1u), channel(colour, 2u)};
      }
      if (face.has(texturedFlags)) {
        constexpr std::array<std::uint32_t, 4> texels{0x10u, 0x14u, 0x18u, 0x1Au};
        const std::uint32_t at = core_.mem_r16(face.at + texels[stored]);
        read.view.u = channel(at, 0u);
        read.view.v = channel(at, 1u);
      }
      polygon.push_back(read);
    }
    if (codes != 0u || !anyNear(polygon)) {
      return std::nullopt;
    }
    for (const Plane &plane : planes_) {
      polygon = plane.clip(polygon);
    }
    return polygon;
  }

  void writeBatch(std::uint32_t first, std::uint32_t faces) {
    if (faces == 0u) {
      return;
    }
    setFogColour();
    psx::cpu::callGuestNow(core_, owner, layout_.writeFaces, first, vertices_, faces);
  }

  void setFogColour() {
    for (std::uint32_t index = 0; index < 3u; ++index) {
      core_.gte().writeControl(21u + index, core_.mem_r16(layout_.fogColour + (index * 2u)) << 4);
    }
  }

  Core &core_;
  const ScreenLayout &layout_;
  std::uint32_t face_;
  std::uint32_t vertices_;
  std::uint32_t count_;
  std::uint32_t projected_;
  std::uint32_t views_;
  float tooNear_ = 0.0F;
  std::array<Plane, 5> planes_{};
};

} // namespace

void FaceClip::write(Core &core, const ScreenLayout &layout) {
  const std::uint32_t ra = core.r[psx::cpu::kRa];
  core.r[psx::cpu::kSp] -= frameSize;
  ClippedList(core, layout).write();
  core.r[psx::cpu::kSp] += frameSize;
  core.r[psx::cpu::kRa] = ra;
}

} // namespace spider::render
