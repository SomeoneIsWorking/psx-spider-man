#pragma once

#include "render/screen_layout.h"

class Core;

namespace spider::render {

// A face's OT slot spans 4 view units of its sort z (the slot offset is z & ~3).
inline constexpr float slotViewUnits = 4.0f;

// The flagged face writer (Spider-Man 1 0x8007F394): writes the faces of a flagged vertex list
// (ScreenCull's flagged passes) as GPU packets into the ordering table, each with its fog
// overlay. Natively a face is rejected against the widened left edge rather than its words' sign
// bits.
class FaceWriter {
public:
  static void write(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
