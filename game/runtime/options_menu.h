// options_menu.h — the one OPTIONS of both games: the port's menu (assets/menu).
//
// The title menu's OPTIONS opens it instead of the game's own page, and the pause menu, which has
// no such row, gets one.
#pragma once

#include "image_identity.h"
#include "pad_delivery.h"
#include "runtime/shell_overlay.h"

#include <cstdint>
#include <optional>

class Core;

namespace spider {

class OptionsMenu {
public:
  // Where a title keeps the code and the words.
  struct Layout {
    OverlayList overlays;
    // In the shell: the OPTIONS page, which returns 0 to go back to the title menu.
    std::uint32_t shellOptionsPage;
    // Frames the title menu has seen no button for; at 900 an attract demo starts.
    std::uint32_t idleFrames;
    // The player record's pointer; 0 while no level is up.
    std::uint32_t playerList;

    // Menu_add(menu, text), and Menu_isChosen(menu, text), which compares the chosen row's text.
    std::uint32_t menuAdd;
    std::uint32_t menuIsChosen;
    std::uint32_t menuRowBytes;
    // The pause menu; the pointer to the text of its row "Restart level"; the text "options".
    std::uint32_t pauseMenu;
    std::uint32_t restartText;
    std::uint32_t optionsText;
  };

  template <const Layout &layout> static void install(Core &core) {
    install(
        core,
        layout,
        [](Core *guest) {
          menuAdd(*guest, layout);
        },
        [](Core *guest) {
          menuIsChosen(*guest, layout);
        });
  }

  // Each pad frame: owns the shell's page once the shell is loaded, holds the attract demo back
  // while the menu is open, and withholds the buttons that closed it until they are let go.
  psx::input::PadDelivery
  follow(Core &core, const Layout &layout, const psx::input::PadDelivery &pad);

private:
  using Override = void (*)(Core *);

  static void install(Core &core, const Layout &layout, Override add, Override isChosen);
  static void menuAdd(Core &core, const Layout &layout);
  static void menuIsChosen(Core &core, const Layout &layout);
  static void openFromTitle(Core *core);
  static bool onPauseMenu(Core &core, const Layout &layout);

  std::optional<psx::cpu::NativeKey> page_;
  std::uint16_t spent_ = 0;
};

} // namespace spider
