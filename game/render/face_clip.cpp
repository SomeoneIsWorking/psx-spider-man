#include "render/face_clip.h"

#include "core.h"
#include "guest_call.h"
#include "r3000.h"
#include "render/screen_window.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace spider::render {
namespace {

constexpr std::string_view owner = "Spider face clip";

// A face record: flags with its length in words at bit 18, vertex indices, colours, texels.
constexpr std::uint32_t triangleFlag = 0x10u;
constexpr std::uint32_t texturedFlags = 3u;
constexpr std::uint32_t clippedFlag = 0x80u;
constexpr std::uint32_t colouredFlag = 0x800u;
constexpr unsigned lengthShift = 18u;
// A list's vertices start after its header, one face normal each following them.
constexpr std::uint32_t listHeader = 0x1Cu;
// A face whose normal's y is below this is never cut.
constexpr int uncutNormal = -3999;
constexpr std::uint32_t screenCodes = 0x3Fu;
constexpr std::uint32_t frameSize = 0x68u;
// Retail's edges at a focal length of 276: half-widths of 256 and 120, all in tenths.
constexpr int focal = 2760;
constexpr int halfHeight = 1200;
constexpr int widthUnit = 10;
constexpr int retailHalfWidth = 256;
constexpr int whole = 0x1000;
constexpr std::uint32_t depthCue = 0x4A780010u;

// A vertex as the clip buffers hold it: SXY, view z, view x and y, colour, texels.
constexpr std::uint32_t clipStride = 0x14u;
struct ClipVertex {
  int z = 0;
  int x = 0;
  int y = 0;
  std::uint32_t colour = 0;
  std::uint32_t texels = 0;
};
using Polygon = std::vector<ClipVertex>;

int half(std::uint32_t word) {
  return static_cast<std::int16_t>(word & 0xFFFFu);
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

// The far colour the depth cue blends towards, one word's three bytes.
void blendTowards(psx::cpu::Gte &gte, std::uint32_t word) {
  for (std::uint32_t channel = 0; channel < 3u; ++channel) {
    gte.writeControl(21u + channel, ((word >> (8u * channel)) & 0xFFu) << 4);
  }
}

// `from` moved `part` / 0x1000 of the way to `to`, each byte alone.
std::uint32_t blend(psx::cpu::Gte &gte, std::uint32_t from, std::uint32_t to, int part) {
  gte.writeData(8u, static_cast<std::uint32_t>(part));
  gte.writeData(6u, from);
  blendTowards(gte, to);
  gte.execute(depthCue);
  return gte.readData(22u);
}

struct Plane {
  // The coordinate the plane bounds, or none for the near plane.
  int ClipVertex::*axis;
  // Outside is axis * slope > z * bound, or z < bound for the near plane.
  int slope;
  int bound;

  [[nodiscard]] bool outside(int value, int z) const {
    return axis == nullptr ? z < bound : z * bound < value * slope;
  }
  [[nodiscard]] bool outside(const ClipVertex &vertex) const {
    return outside(axis == nullptr ? 0 : vertex.*axis, vertex.z);
  }

  // The cut between a vertex inside and one outside.
  [[nodiscard]] ClipVertex
  cut(psx::cpu::Gte &gte, const Face &face, const ClipVertex &inside, const ClipVertex &out) const {
    ClipVertex result = out;
    int part = whole;
    if (axis == nullptr) {
      part = (inside.z - bound) * whole / (inside.z - out.z);
      result.z = bound;
    } else {
      // Retail's six halvings, kept on the outside.
      int at = whole / 2;
      for (int step = whole / 4, count = 0; count < 6; ++count, step >>= 1) {
        const int value = inside.*axis + (((out.*axis - inside.*axis) * at) >> 12);
        const int z = inside.z + (((out.z - inside.z) * at) >> 12);
        if (outside(value, z)) {
          part = at;
          result.*axis = value;
          result.z = z;
          at -= step;
        } else {
          at += step;
        }
      }
    }
    for (int ClipVertex::*other : {&ClipVertex::x, &ClipVertex::y}) {
      if (other != axis) {
        result.*other = inside.*other + (((out.*other - inside.*other) * part) >> 12);
      }
    }
    if (face.has(texturedFlags)) {
      result.texels = blend(gte, inside.texels, out.texels, part);
    }
    if (face.has(colouredFlag)) {
      result.colour = blend(gte, inside.colour, out.colour, part);
    }
    return result;
  }

  // The part of `polygon` inside; empty when none is.
  [[nodiscard]] Polygon clip(psx::cpu::Gte &gte, const Face &face, const Polygon &polygon) const {
    Polygon kept;
    for (std::size_t at = 0; at < polygon.size(); ++at) {
      const ClipVertex &here = polygon[at];
      const ClipVertex &next = polygon[(at + 1u) % polygon.size()];
      const bool hereOut = outside(here);
      const bool nextOut = outside(next);
      if (!hereOut) {
        kept.push_back(here);
      }
      if (hereOut != nextOut) {
        kept.push_back(hereOut ? cut(gte, face, next, here) : cut(gte, face, here, next));
      }
    }
    return kept;
  }
};

class ClippedList {
public:
  ClippedList(Core &core, const ScreenLayout &layout)
      : core_(core), layout_(layout), list_(core.r[psx::cpu::kA0]), face_(core.r[psx::cpu::kA1]),
        vertices_(core.r[psx::cpu::kA2]), count_(core.r[psx::cpu::kA3]),
        projected_(core.mem_r32(layout.projectedVertices)),
        views_(core.mem_r32(layout.viewVertices)) {
    const std::uint32_t window = core.mem_r32(layout.screenWindow);
    const int halfWidth = (retailHalfWidth + ScreenBounds::margin(core)) * widthUnit;
    tooNear_ = core.mem_r16(window + 0xEu) >> 1;
    planes_ = {{{nullptr, 0, static_cast<int>(core.mem_r16(window + 8u))},
                {&ClipVertex::x, focal, halfWidth},
                {&ClipVertex::x, -focal, halfWidth},
                {&ClipVertex::y, focal, halfHeight},
                {&ClipVertex::y, -focal, halfHeight}}};
  }

  void write() {
    core_.mem_w32(layout_.clipList, list_);
    const std::uint32_t normals = list_ + listHeader + (core_.mem_r16(list_ + 2u) * 8u);
    std::uint32_t batch = face_;
    std::uint32_t batched = 0;
    for (std::uint32_t index = 0; index < count_; ++index) {
      const Face face{.at = face_, .flags = core_.mem_r32(face_)};
      face_ += (face.flags >> lengthShift) * 4u;
      Polygon polygon;
      if (face.has(clippedFlag) &&
          half(core_.mem_r16(normals + (index * 8u) + 2u)) >= uncutNormal) {
        polygon = clip(face);
      }
      if (polygon.empty()) {
        ++batched;
        continue;
      }
      writeBatch(batch, batched);
      writeClipped(polygon);
      batch = face_;
      batched = 0;
    }
    writeBatch(batch, batched);
  }

private:
  [[nodiscard]] bool anyNear(const Polygon &polygon) const {
    return std::ranges::any_of(polygon, [&](const ClipVertex &v) {
      return v.z <= tooNear_;
    });
  }

  // The face cut at every plane, or nothing where the plain writer takes it whole.
  [[nodiscard]] Polygon clip(const Face &face) {
    Polygon polygon;
    std::uint32_t codes = screenCodes;
    core_.mem_w32(layout_.clipFace, face.at);
    for (std::size_t corner = 0; corner < face.corners(); ++corner) {
      const std::uint32_t stored = face.stored(corner);
      const std::uint32_t vertex = core_.mem_r8(face.at + 4u + stored) * 8u;
      codes &= core_.mem_r16(projected_ + vertex + 6u);
      ClipVertex read{.z = half(core_.mem_r16(projected_ + vertex + 4u)),
                      .x = half(core_.mem_r16(views_ + vertex)),
                      .y = half(core_.mem_r16(views_ + vertex + 2u))};
      if (face.has(colouredFlag)) {
        read.colour = core_.mem_r32(core_.mem_r32(layout_.colourTable) +
                                    (core_.mem_r8(face.at + 8u + stored) * 4u));
      }
      if (face.has(texturedFlags)) {
        constexpr std::array<std::uint32_t, 4> texels{0x10u, 0x14u, 0x18u, 0x1Au};
        read.texels = core_.mem_r16(face.at + texels[stored]);
      }
      polygon.push_back(read);
    }
    if (codes != 0u || !anyNear(polygon)) {
      return {};
    }
    for (const Plane &plane : planes_) {
      polygon = plane.clip(core_.gte(), face, polygon);
      if (polygon.empty()) {
        return {};
      }
    }
    return anyNear(polygon) ? polygon : Polygon{};
  }

  void writeBatch(std::uint32_t first, std::uint32_t faces) {
    if (faces == 0u) {
      return;
    }
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
      core_.gte().writeControl(21u + channel,
                               core_.mem_r16(layout_.fogColour + (channel * 2u)) << 4);
    }
    psx::cpu::callGuestNow(core_, owner, layout_.writeFaces, first, vertices_, faces);
  }

  void writeClipped(const Polygon &polygon) {
    std::uint32_t out = layout_.clipBuffer;
    core_.mem_w32(layout_.clipSource, out);
    for (const ClipVertex &vertex : polygon) {
      core_.mem_w32(out + 4u, static_cast<std::uint32_t>(vertex.z));
      core_.mem_w16(out + 8u, static_cast<std::uint16_t>(vertex.x));
      core_.mem_w16(out + 0xAu, static_cast<std::uint16_t>(vertex.y));
      core_.mem_w32(out + 0xCu, vertex.colour);
      core_.mem_w32(out + 0x10u, vertex.texels);
      out += clipStride;
    }
    psx::cpu::callGuestNow(
        core_, owner, layout_.writeClipped, static_cast<std::uint32_t>(polygon.size()));
  }

  Core &core_;
  const ScreenLayout &layout_;
  std::uint32_t list_;
  std::uint32_t face_;
  std::uint32_t vertices_;
  std::uint32_t count_;
  std::uint32_t projected_;
  std::uint32_t views_;
  int tooNear_ = 0;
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
