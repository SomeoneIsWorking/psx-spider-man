#include "runtime/options_menu.h"

#include "core.h"
#include "game.h"
#include "guest_abi.h"
#include "native_dispatch.h"

#include <lucent/log.h>

namespace spider {
namespace {

constexpr std::uint32_t chosenRow = 0xEu;
constexpr std::uint32_t firstRowText = 0x28u;

void open(Core &core, const char *from) {
  core.game->rml_overlay.setVisible(true);
  lucent::info("options", "OPTIONS of the {} opens the port's menu", from);
}

} // namespace

void OptionsMenu::install(Core &core, const Layout &layout, Override add, Override isChosen) {
  psx::cpu::installNativeOverride(core, layout.menuAdd, "Spider Menu_add", add);
  psx::cpu::installNativeOverride(core, layout.menuIsChosen, "Spider Menu_isChosen", isChosen);
}

// Whether the call asks the pause menu about "Restart level".
bool OptionsMenu::onPauseMenu(Core &core, const Layout &layout) {
  const std::uint32_t menu = core.r[psx::cpu::kA0];
  return menu != 0u && menu == core.mem_r32(layout.pauseMenu) &&
         core.r[psx::cpu::kA1] == core.mem_r32(layout.restartText);
}

void OptionsMenu::menuAdd(Core &core, const Layout &layout) {
  const bool restart = onPauseMenu(core, layout);
  const std::uint32_t menu = core.r[psx::cpu::kA0];
  if (!psx::cpu::callOriginalOrPropagate(core, layout.menuAdd) || !restart) {
    return;
  }
  core.r[psx::cpu::kA0] = menu;
  core.r[psx::cpu::kA1] = layout.optionsText;
  (void)psx::cpu::callOriginalOrPropagate(core, layout.menuAdd);
}

// A press of Confirm asks about "Restart level" first, then about the other rows the game knows.
void OptionsMenu::menuIsChosen(Core &core, const Layout &layout) {
  if (onPauseMenu(core, layout)) {
    const std::uint32_t menu = core.r[psx::cpu::kA0];
    const std::uint32_t row = core.mem_r8(menu + chosenRow);
    if (core.mem_r32(menu + row * layout.menuRowBytes + firstRowText) == layout.optionsText) {
      open(core, "pause menu");
    }
  }
  (void)psx::cpu::callOriginalOrPropagate(core, layout.menuIsChosen);
}

void OptionsMenu::openFromTitle(Core *core) {
  open(*core, "title menu");
  core->r[psx::cpu::kV0] = 0;
}

psx::input::PadDelivery
OptionsMenu::follow(Core &core, const Layout &layout, const psx::input::PadDelivery &pad) {
  if (const std::uint32_t shell = shellBase(core, layout.overlays); shell != 0u) {
    // Every load of the shell is another image, and its code is one only once it is relocated.
    const std::uint32_t page = shell + layout.shellOptionsPage;
    const std::optional<psx::cpu::ImageIdentity> image = core.imageCatalog().resolve(page);
    if (image && page_ != psx::cpu::NativeKey{*image, page}) {
      page_ = psx::cpu::NativeKey{*image, page};
      if (!core.nativeDispatcher().isInstalled(*page_)) {
        psx::cpu::installNativeOverride(core, page, "Spider title OPTIONS", openFromTitle);
      }
    }
  }

  const bool open = core.game->rml_overlay.visible();
  if (open && core.mem_r32(layout.idleFrames) != 0u) {
    core.mem_w32(layout.idleFrames, 0u);
  }

  const auto held = static_cast<std::uint16_t>(~(pad.packet.bytes[2] | pad.packet.bytes[3] << 8));
  spent_ = open ? std::uint16_t{0xFFFFu} : static_cast<std::uint16_t>(spent_ & held);
  psx::input::PadDelivery delivered = pad;
  delivered.packet.bytes[2] |= static_cast<std::uint8_t>(spent_ & 0xFFu);
  delivered.packet.bytes[3] |= static_cast<std::uint8_t>(spent_ >> 8);
  return delivered;
}

} // namespace spider
