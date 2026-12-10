#pragma once

#include "render/screen_layout.h"

class Core;

namespace spider::render {

// The subdivision face writers split a near face into a grid of flagged words at the scratchpad
// (row stride 0x80, column stride 0x10, a2 cells a side), then call a seal to step the words along
// each outer edge by one pixel and load s6 with the cell reject mask. Natively each grid word's
// left and right flags are then taken against the widened screen, so a cell in a canvas margin is
// kept.
class SplitGrid {
public:
  static void triangle(Core &core, const ScreenLayout &layout);
  static void quad(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
