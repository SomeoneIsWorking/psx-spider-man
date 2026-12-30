#include "runtime/runtime.h"

#include "game.h"
#include "runtime/stick_camera.h"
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
  StickCamera::of(core).mouseMoved(core.game->pad.mouseLook());
  pad_.deliver(core, options_.follow(core, optionsLayout_, delivery));
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  if (shellBase(core, optionsLayout_.overlays) != 0u) {
    return spider::touchButtonsShown(TouchMoment::FrontEnd);
  }
  return spider::touchButtonsShown(
      core.mem_r32(optionsLayout_.pauseMenu) != 0u ? TouchMoment::Paused : TouchMoment::Play);
}

// The pause menu, its page in the word before it: 1 the rows, where Start resumes, the others go
// back with Triangle.
psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  using psx::input::EscapeStep;
  if (!quickSaveReady(core) || core.mem_r32(optionsLayout_.playerList) == 0u) {
    return {}; // the front end, a movie, a comic page
  }
  if (core.mem_r32(optionsLayout_.pauseMenu) == 0u) {
    return EscapeStep::pause(psx::input::kButtonStart);
  }
  constexpr std::uint32_t pageRows = 1u;
  const bool rows = core.mem_r32(optionsLayout_.pauseMenu - 4u) == pageRows;
  return EscapeStep::back(rows ? psx::input::kButtonStart : psx::input::kButtonTriangle);
}

bool Runtime::waitsForStart(Core &core) const {
  return core.mem_r32(optionsLayout_.playerList) == 0u;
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
