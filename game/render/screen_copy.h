#pragma once

class Core;

namespace spider::render {

struct ScreenLayout;

// MoveImage from one frame buffer to the other. A GPU copy moves the 512 guest columns only, and at
// 16:9 the target would keep the older picture at both sides (the game over screen, whose two
// buffers then differ). The whole picture is drawn over instead, from the source buffer's canvas.
class ScreenCopy {
public:
  static void moveImage(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
