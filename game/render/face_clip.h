#pragma once

#include "render/screen_layout.h"

namespace spider::render {

// Faces flagged to be cut at the picture's edges (Spider-Man 1 0x80077EC8): a list with a vertex
// near the eye. Retail cuts them at a half-width of 256 whatever the window says; natively the cut
// is at the picture's own edge.
class FaceClip {
public:
  static void write(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
