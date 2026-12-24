#include "runtime/runtime.h"

#include "game.h"
#include "runtime/title_painting.h"

namespace spider {

Runtime::Runtime(const psx::hle::StockVSync &vsync,
                 const psx::input::StockPadBuffers::Layout &pad,
                 const ButtonSetup &buttons,
                 const OptionsMenu::Layout &options,
                 const SoundSettings::Layout &sound,
                 std::uint32_t dmaCallbackTable)
    : vsync_(vsync), pad_(pad), buttons_(buttons), optionsLayout_(options), soundLayout_(sound),
      dmaCallbacks_(dmaCallbackTable) {}

void Runtime::registerOverrides(Game &game) {
  vsync_.bind(game);
  dmaCallbacks_.bind(game);
}

void Runtime::deliverPad(Core &core, const psx::input::PadDelivery &delivery) {
  keepStockButtons(core, buttons_);
  SoundSettings::follow(core, soundLayout_);
  pad_.deliver(core, options_.follow(core, optionsLayout_, delivery));
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  if (shellBase(core, optionsLayout_.overlays) != 0u) {
    return spider::touchButtonsShown(TouchMoment::FrontEnd);
  }
  return spider::touchButtonsShown(
      core.mem_r32(optionsLayout_.pauseMenu) != 0u ? TouchMoment::Paused : TouchMoment::Play);
}

bool Runtime::quickLoadReady(Core &core) const {
  return quickSaveReady(core) || shellBase(core, optionsLayout_.overlays) != 0u;
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &aspectPolicy_;
}

std::optional<psx::present::ArtScene> Runtime::panelArt(psx::cd::Disc &disc) const {
  return titlePainting(disc);
}

} // namespace spider
