#pragma once

#include "render/screen_layout.h"

class Core;

namespace spider::render {

// The subdivision face writers split a near face into a grid of flagged words at the scratchpad
// (row stride 0x80, column stride 0x10, a2 cells a side; a quad is two triangles filled in turn),
// then call a seal to step the words along each outer edge by one pixel and load s6 with the cell
// reject mask. The guest fills the grid from view positions rounded to whole units and from texture
// coordinates cut to whole texels. Natively each vertex keeps its word and also gets the place,
// depth and texel fraction it has on the unsplit face, so the pieces of a face lie where the face
// does. Each grid word's left and right flags are taken against the widened screen, so a cell in a
// canvas margin is kept. RE: spider-man-decomp docs/notes/split-faces.md.
class SplitGrid {
public:
  static void fillFirst(Core &core, const ScreenLayout &layout);
  static void fillSecond(Core &core, const ScreenLayout &layout);
  static void triangle(Core &core, const ScreenLayout &layout);
  static void quad(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
