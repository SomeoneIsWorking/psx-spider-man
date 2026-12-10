#pragma once

#include "render/screen_layout.h"

class Core;

namespace spider::render {

// The hand-written vertex passes that project a list (RTPS per vertex) and outcode it against the
// screen window. Natively they compare against the widened bounds, so a polygon in the canvas
// margin is kept. The packed flagged passes write flagged words (ScreenBounds::flagged) to the
// scratchpad for the face writer; the AND they return carries bit 13 as "every vertex left of the
// window".
class ScreenCull {
public:
  static void plain(Core &core, const ScreenLayout &layout);
  static void packed12(Core &core, const ScreenLayout &layout);
  static void packed16(Core &core, const ScreenLayout &layout);
  static void untranslated(Core &core, const ScreenLayout &layout);
  static void clip(Core &core, const ScreenLayout &layout);
  static void flaggedOffset(Core &core, const ScreenLayout &layout);
  static void flagged12(Core &core, const ScreenLayout &layout);
  static void flagged16(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
