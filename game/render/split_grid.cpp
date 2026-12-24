#include "render/split_grid.h"

#include "core.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render.h"
#include "render/screen_window.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace spider::render {
namespace {

constexpr std::uint32_t grid = 0x1F800000u;
constexpr std::uint32_t rowStride = 0x80u;
constexpr std::uint32_t columnStride = 0x10u;
constexpr std::uint32_t rejectMask = 0x6000E000u;
constexpr std::uint32_t skipBit = 0x40u;
// How far an edge vertex's place moves of the whole pixel its word is stepped: enough to cover the
// seam to a neighbour split otherwise, too little to shift the picture.
constexpr float edgeCover = 0.25F;
// A grid vertex: its word, its texture coordinates.
constexpr std::uint32_t gridTexels = 8u;
// A projected vertex: SXY, view z; its view x and y lie a fixed way on.
constexpr std::uint32_t projectedZ = 4u;
constexpr std::uint32_t projectedView = 0x1F40u;
constexpr std::uint32_t packetTexels = 0xCu;
// s6 while a face has texture coordinates.
constexpr std::uint32_t texturedBit = 0x40000000u;
// The guest's own clamps of a grid vertex.
constexpr float maxX = 1022.0F;
constexpr float maxY = 510.0F;
constexpr float minX = -510.0F;
// A place this far from its word at most is one the renderer takes, the edge step included.
constexpr float wordReach = 0.9F;

void note(
    Core &core, std::uint32_t at, std::uint32_t word, const GtePlace &place, std::uint32_t site) {
  core.vertexPlaces.note(at, word, {.place = place, .site = site});
}

struct Projection {
  float focal;
  float centreX;
  float centreY;

  static Projection read(Core &core) {
    constexpr float offsetUnit = 1.0F / 65536.0F;
    psx::cpu::Gte &gte = core.gte();
    const auto offset = [&](std::uint32_t reg) {
      return static_cast<float>(static_cast<std::int32_t>(gte.readControl(reg))) * offsetUnit;
    };
    return {.focal = static_cast<float>(gte.readControl(26u) & 0xFFFFu),
            .centreX = offset(24u),
            .centreY = offset(25u)};
  }
};

// A corner of the unsplit face in view space, with its texture coordinates.
struct Corner {
  float x = 0.0F;
  float y = 0.0F;
  float z = 0.0F;
  float u = 0.0F;
  float v = 0.0F;
  psx::cpu::NotedPlace noted;
};

std::optional<Corner>
readCorner(Core &core, const Projection &projection, std::uint32_t at, std::uint32_t packetVertex) {
  const std::optional<psx::cpu::NotedPlace> noted = core.vertexPlaces.at(at, core.mem_r32(at));
  if (!noted) {
    return std::nullopt;
  }
  Corner corner{.noted = *noted};
  const auto z = static_cast<float>(static_cast<std::int16_t>(core.mem_r16(at + projectedZ)));
  const GtePlace &place = noted->place;
  // The GTE divides by H/2 at least, so a corner nearer than that was not projected where it is: it
  // has only the whole units.
  if (std::abs(place.z - z) < 2.0F) {
    corner.x = (place.x - projection.centreX) * place.z / projection.focal;
    corner.y = (place.y - projection.centreY) * place.z / projection.focal;
    corner.z = place.z;
  } else {
    corner.x = static_cast<float>(static_cast<std::int16_t>(core.mem_r16(at + projectedView)));
    corner.y = static_cast<float>(static_cast<std::int16_t>(core.mem_r16(at + projectedView + 2u)));
    corner.z = z;
  }
  if (packetVertex != 0u) {
    corner.u = static_cast<float>(core.mem_r8(packetVertex + packetTexels));
    corner.v = static_cast<float>(core.mem_r8(packetVertex + packetTexels + 1u));
  }
  return corner;
}

// The guest's word where it is near `place`, or else the word of the pixel nearest it, flagged as
// the guest flags one.
std::uint32_t wordAt(std::uint32_t word, const GtePlace &place, std::uint32_t edge) {
  const int x = static_cast<std::int32_t>(word << 18) >> 18;
  const int y = static_cast<std::int32_t>(word << 2) >> 18;
  if (std::abs(static_cast<float>(x) - place.x) <= wordReach &&
      std::abs(static_cast<float>(y) - place.y) <= wordReach) {
    return word;
  }
  constexpr std::uint32_t beyondBits = 0x40004000u;
  constexpr std::uint32_t behindBit = 0x8000u;
  const auto nearX = static_cast<std::int32_t>(std::lround(std::clamp(place.x, minX, maxX)));
  const auto nearY = static_cast<std::int32_t>(std::lround(std::clamp(place.y, -maxY, maxY)));
  const std::uint32_t sxy =
      (static_cast<std::uint32_t>(nearX) & 0xFFFFu) | (static_cast<std::uint32_t>(nearY) << 16);
  return (sxy & ~(beyondBits | behindBit)) | (~(sxy - edge) & beyondBits) | (word & behindBit);
}

// The half of the face a fill makes. Its vertices are the corners' at (whole - down) / n of `apex`,
// (down - along) / n of `start` and along / n of `end`, `down` cells from the apex.
struct Half {
  Corner start;
  Corner end;
  Corner apex;
  std::uint32_t downStride;
  std::uint32_t alongStride;
};

void placeHalf(Core &core,
               const ScreenLayout &layout,
               const Projection &projection,
               const Half &half,
               bool textured) {
  const std::uint32_t cells = core.r[psx::cpu::kA2];
  const std::uint32_t edge = core.mem_r32(core.mem_r32(layout.screenWindow));
  const auto whole = static_cast<float>(cells);
  for (std::uint32_t down = 0; down <= cells; ++down) {
    for (std::uint32_t along = 0; along <= down; ++along) {
      const float apex = static_cast<float>(cells - down) / whole;
      const float start = static_cast<float>(down - along) / whole;
      const float end = static_cast<float>(along) / whole;
      const auto mix = [&](float Corner::*value) {
        return (half.start.*value * start) + (half.end.*value * end) + (half.apex.*value * apex);
      };
      const float z = mix(&Corner::z);
      if (z <= 0.0F) {
        continue;
      }
      const std::uint32_t at = grid + (down * half.downStride) + (along * half.alongStride);
      GtePlace place = half.start.noted.place;
      place.x = projection.centreX + (projection.focal * mix(&Corner::x) / z);
      place.y = projection.centreY + (projection.focal * mix(&Corner::y) / z);
      place.z = z;
      // Its word is the guest's, which another vertex near the eye may share.
      place.placed = 1u;
      if (textured) {
        place.u = mix(&Corner::u) - static_cast<float>(core.mem_r8(at + gridTexels));
        place.v = mix(&Corner::v) - static_cast<float>(core.mem_r8(at + gridTexels + 1u));
      }
      const std::uint32_t word = wordAt(core.mem_r32(at), place, edge);
      core.mem_w32(at, word);
      note(core, at, word, place, half.start.noted.site);
    }
  }
}

// One grid fill: the guest's own, then its vertices placed. The corners are projected vertices at
// v1 plus a register, their texture coordinates in the unsplit packet at t7, t8 and t9.
void fill(Core &core,
          const ScreenLayout &layout,
          std::uint32_t entry,
          unsigned startRegister,
          bool second) {
  auto &r = core.r;
  const bool textured = (r[psx::cpu::kS6] & texturedBit) != 0u;
  const std::uint32_t base = r[psx::cpu::kV1];
  const Projection projection = Projection::read(core);
  const auto corner = [&](unsigned vertex, unsigned packet) {
    return readCorner(core, projection, r[vertex] + base, textured ? r[packet] : 0u);
  };
  const std::optional<Corner> start = corner(startRegister, psx::cpu::kT7);
  const std::optional<Corner> end = corner(psx::cpu::kS2, psx::cpu::kT8);
  const std::optional<Corner> apex = corner(psx::cpu::kS1, psx::cpu::kT9);
  if (!psx::cpu::callOriginalOrPropagate(core, entry)) {
    return;
  }
  // At native scale the vertices stand on the guest's own pixels, whose rounding its edge step
  // covers.
  if (!start || !end || !apex || projection.focal <= 0.0F ||
      psx::render::videoStatus(core).ires == 1) {
    return;
  }
  placeHalf(core,
            layout,
            projection,
            {.start = *start,
             .end = *end,
             .apex = *apex,
             .downStride = second ? columnStride : rowStride,
             .alongStride = second ? rowStride : columnStride},
            textured);
}

struct Edge {
  unsigned from;
  unsigned to;
  std::int32_t stride;
};

// The edge step (Spider-Man 1 0x8007D534): each inner word of one edge stepped one pixel along the
// edge's x and y directions; leaves t7, t8, t9 and a0 as retail does.
void stepEdge(Core &core, const Edge &edge) {
  auto &r = core.r;
  const std::uint32_t diff = r[edge.to] - r[edge.from];
  const std::uint32_t across = ((diff & 0x2000u) - 0x1000u) << 4;
  const std::uint32_t along =
      (static_cast<std::uint32_t>(static_cast<std::int32_t>(diff) >> 28) & 2u) - 1u;
  const std::uint32_t step = across - along;
  const auto stride = static_cast<std::uint32_t>(edge.stride);
  std::uint32_t at = r[psx::cpu::kA0] + stride;
  auto count = static_cast<std::int32_t>(r[psx::cpu::kA2]) - 1;
  std::uint32_t word = 0;
  do {
    const std::uint32_t unstepped = core.mem_r32(at);
    std::optional<psx::cpu::NotedPlace> noted = core.vertexPlaces.at(at, unstepped);
    word = unstepped + step;
    core.mem_w32(at, word);
    if (noted) {
      noted->place.x -= edgeCover * static_cast<float>(static_cast<std::int32_t>(along));
      noted->place.y += edgeCover * static_cast<float>(static_cast<std::int32_t>(across) >> 16);
      note(core, at, word, noted->place, noted->site);
    }
    --count;
    at += stride;
  } while (count > 0);
  r[psx::cpu::kT6] = stride;
  r[psx::cpu::kT7] = word;
  r[psx::cpu::kT8] = static_cast<std::uint32_t>(count);
  r[psx::cpu::kT9] = step;
  r[psx::cpu::kA0] = at;
}

template <std::size_t N>
void seal(Core &core, const ScreenLayout &layout, const std::array<Edge, N> &edges, bool triangle) {
  auto &r = core.r;
  r[psx::cpu::kS7] = r[psx::cpu::kRa];
  r[psx::cpu::kA0] = grid;
  r[psx::cpu::kS6] = rejectMask;
  // Enter Electro's seals return early, edges unstepped, while the skip word's bit is set.
  bool stepped = true;
  if (layout.sealSkip != 0u) {
    r[psx::cpu::kT8] = core.mem_r32(layout.sealSkip) & skipBit;
    stepped = r[psx::cpu::kT8] == 0u;
  }
  if (stepped) {
    for (const Edge &edge : edges) {
      stepEdge(core, edge);
    }
  }
  // At 4:3 the words keep retail's flags, stepped as they are.
  if (ScreenBounds::margin(core) == 0) {
    return;
  }
  const ScreenBounds bounds = ScreenBounds::read(core, layout);
  const std::uint32_t cells = r[psx::cpu::kA2];
  for (std::uint32_t row = 0; row <= cells; ++row) {
    const std::uint32_t columns = triangle ? row : cells;
    for (std::uint32_t column = 0; column <= columns; ++column) {
      const std::uint32_t at = grid + row * rowStride + column * columnStride;
      const std::uint32_t stepped = core.mem_r32(at);
      const std::uint32_t word = bounds.widenedFlags(stepped);
      // Only a margin word changes; its place stays, the GPU reading x from bits 0-10.
      if (word != stepped) {
        const std::optional<psx::cpu::NotedPlace> noted = core.vertexPlaces.at(at, stepped);
        core.mem_w32(at, word);
        if (noted) {
          note(core, at, word, noted->place, noted->site);
        }
      }
    }
  }
}

} // namespace

void SplitGrid::fillFirst(Core &core, const ScreenLayout &layout) {
  fill(core, layout, layout.fillFirstHalf, psx::cpu::kS0, false);
}

void SplitGrid::fillSecond(Core &core, const ScreenLayout &layout) {
  fill(core, layout, layout.fillSecondHalf, psx::cpu::kS3, true);
}

void SplitGrid::triangle(Core &core, const ScreenLayout &layout) {
  using namespace psx::cpu;
  seal(core,
       layout,
       std::array{Edge{kT1, kT2, 0x90}, Edge{kT2, kT0, -0x10}, Edge{kT0, kT1, -0x80}},
       true);
}

void SplitGrid::quad(Core &core, const ScreenLayout &layout) {
  using namespace psx::cpu;
  seal(
      core,
      layout,
      std::array{
          Edge{kT1, kT3, 0x10}, Edge{kT3, kT2, 0x80}, Edge{kT2, kT0, -0x10}, Edge{kT0, kT1, -0x80}},
      false);
}

} // namespace spider::render
