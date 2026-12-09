#include "runtime/debug_menu.h"

#include "runtime/level_warp.h"

#include "core.h"

#include <vector>

namespace spider {

DebugMenu::DebugMenu(WarpOf warpOf) {
  warp({
      .levels = {"level"},
      .places =
          [warpOf](Core &core) {
            std::vector<psx::game::WarpPlace> levels;
            const LevelWarp *warp = warpOf(core);
            if (warp == nullptr) {
              return levels;
            }
            for (int row = 0; row < warp->tableCount(core); ++row) {
              std::string name = warp->tableName(core, row);
              levels.push_back({
                  .name = name,
                  .arrive =
                      [warpOf, name](Core &target) {
                        return warpOf(target)->arm(name);
                      },
              });
            }
            return levels;
          },
      .refusal =
          [warpOf](Core &core) {
            return warpOf(core) != nullptr ? std::string() : "the game loop is not running";
          },
  });
}

} // namespace spider
