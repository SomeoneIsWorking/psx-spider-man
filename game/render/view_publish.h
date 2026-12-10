#pragma once

#include "render/screen_layout.h"

class Core;

namespace spider::render {

// View_publish(camera, window, ot): publishes the window and frustum, then draws the object lists.
// Natively its side planes span the widened screen while H and OFX keep the retail window's.
class ViewPublish {
public:
  static void publish(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
