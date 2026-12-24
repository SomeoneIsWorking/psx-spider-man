// web_moves.h — a web move by its own key or touch button.
//
// The originals ask for one with the web button and a direction, which Player_web reads from the
// player's stick bytes: up is impact webbing, down the yank, right the dome, left the spikes. While
// he runs they leave out the direction he runs in, so a move needs him to stop first. Here a move's
// key names its direction, running or not, and so does the d-pad beside a pushed stick; the guest's
// own Player_web does the rest.
#pragma once

#include <cstdint>

class Core;

namespace spider {

class WebMoves {
public:
  // Where a title keeps the code and the player record's words.
  struct Layout {
    std::uint32_t playerWeb;
    std::uint32_t playerList;
    // Non-zero while an attract demo plays its recorded pad.
    std::uint32_t demoPlayback;
    std::uint32_t padRecord;
    // The stick bytes: down positive, then right positive.
    std::uint32_t stickDown;
    std::uint32_t stickRight;
    // Player_web has seen this press; the press began in a run, whose direction it leaves out.
    std::uint32_t webSeen;
    std::uint32_t webFromRun;
  };

  template <const Layout &layout> static void install(Core &core) {
    install(core, layout, [](Core *guest) {
      playerWeb(*guest, layout);
    });
  }

private:
  static void install(Core &core, const Layout &layout, void (*override)(Core *));
  static void playerWeb(Core &core, const Layout &layout);
};

} // namespace spider
