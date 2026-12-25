#pragma once

class Core;

namespace spider::render {

struct ScreenLayout;

// The pause screen's 512-column pieces run to the edges of the wide picture: the blue backing
// round the emblem, a mesh whose outermost vertices lie on the screen's sides, and the streak
// behind the button line. Only those vertices move, so the emblem and the menu box keep their
// place and shape.
class PauseScreen {
public:
  static void backing(Core &core, const ScreenLayout &layout);
  static void menu(Core &core, const ScreenLayout &layout);
  // The streak of every other screen with a button line (game over, training).
  static void bar(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
