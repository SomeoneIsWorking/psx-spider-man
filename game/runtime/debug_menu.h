// debug_menu.h — a Spider-Man title's debug menu: the level warp over the guest's own level table.
#pragma once

#include "core.h"
#include "game.h"
#include "title_debug_menu.h"

namespace spider {

class LevelWarp;

class DebugMenu final : public psx::game::TitleDebugMenu {
public:
  // The running title's warp, or null while its game loop is not running.
  using WarpOf = LevelWarp *(*)(Core &core);

  explicit DebugMenu(WarpOf warpOf);

  // The warp of the running Driver (its levelWarp()), or null before it runs.
  template <class Driver> static LevelWarp *runningWarp(Core &core) {
    Driver *driver = core.game->frameDriverIf<Driver>();
    return driver != nullptr ? &driver->levelWarp() : nullptr;
  }
};

} // namespace spider
