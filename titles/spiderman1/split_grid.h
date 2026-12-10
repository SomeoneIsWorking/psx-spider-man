#pragma once

#include <cstdint>

class Core;

namespace spider::spider1 {

// The subdivision face writers split a near face into a grid of flagged words at the scratchpad
// (row stride 0x80, column stride 0x10, a2 cells a side), then call one of these to step the words
// along each outer edge by one pixel and load s6 with the cell reject mask. Natively each grid
// word's left and right flags are then taken against the widened screen, so a cell in a canvas
// margin is kept.
inline constexpr std::uint32_t sealTriangleGrid = 0x8007D57Cu;
inline constexpr std::uint32_t sealQuadGrid = 0x8007D5C0u;

class SplitGrid {
public:
  static void install(Core &core);

private:
  static void triangle(Core *core);
  static void quad(Core *core);
};

} // namespace spider::spider1
