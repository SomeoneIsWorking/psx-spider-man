#include "render/split_grid.h"

#include "core.h"
#include "emit_memory.h"
#include "r3000.h"
#include "render/screen_window.h"

#include <array>

namespace spider::render {
namespace {

constexpr std::uint32_t grid = 0x1F800000u;
constexpr std::uint32_t rowStride = 0x80u;
constexpr std::uint32_t columnStride = 0x10u;
constexpr std::uint32_t rejectMask = 0x6000E000u;
constexpr std::uint32_t skipBit = 0x40u;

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
    word = core.mem_r32(at) + step;
    core.mem_w32(at, word);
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
  const psx::present::EmitMemory memory(core);
  const std::uint32_t cells = r[psx::cpu::kA2];
  for (std::uint32_t row = 0; row <= cells; ++row) {
    const std::uint32_t columns = triangle ? row : cells;
    for (std::uint32_t column = 0; column <= columns; ++column) {
      const std::uint32_t at = grid + row * rowStride + column * columnStride;
      const psx::gte::ProjectedVertex vertex = memory.loadVertex(at);
      const std::uint32_t word = bounds.widenedFlags(vertex.word());
      // Only a margin word changes; its place stays, the GPU reading x from bits 0-10.
      if (word != vertex.word()) {
        memory.storeVertex(at, psx::gte::ProjectedVertex(word, vertex.place()));
      }
    }
  }
}

} // namespace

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
