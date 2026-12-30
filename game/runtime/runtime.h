#pragma once

#include "game_runtime.h"
#include "guest_widescreen_projection.h"
#include "runtime/controls.h"
#include "runtime/options_menu.h"
#include "runtime/sound_settings.h"
#include "stock_dma_callbacks.h"
#include "stock_pad_buffers.h"
#include "stock_vsync.h"

#include <cstdint>
#include <optional>

namespace spider {

// What both Spider-Man titles share at the framework seam: libetc VSync as the field boundary,
// libpad's receive buffers, libapi's DMA callback table, and the Record picture whose 16:9 canvas
// carries the margins.
class Runtime : public psx::game::GameRuntime {
public:
  void registerOverrides(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;
  // Both pad decoders (Spider-Man 1 0x8006B514, Enter Electro 0x80076730) read ID 0x73 and its
  // stick bytes.
  bool analogPad() const override {
    return true;
  }
  // The right stick, the mouse and a drag on the screen turn the view (StickCamera).
  bool hostOwnsRightStick() const override {
    return true;
  }
  psx::input::CameraStickAxes cameraStickAxes() const override {
    return psx::input::CameraStickAxes::TurnAndTilt;
  }
  bool mouseLook() const override {
    return true;
  }
  psx::input::TouchLayout touchLayout() const override {
    return touchControls();
  }
  std::uint32_t touchButtonsShown(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool waitsForStart(Core &core) const override;
  // The stage-boundary autosave (StageAutosave) keeps CardAutosave copies.
  bool autosaves() const override {
    return true;
  }
  bool quickSaves() const override {
    return true;
  }
  // The front end loads a quick save as well as a level does, but is not worth one.
  bool quickLoadReady(Core &core) const override;
  // The title screen's painting.
  std::optional<psx::present::ArtScene> panelArt(psx::cd::Disc &disc) const override;

protected:
  Runtime(const psx::hle::StockVSync &vsync,
          const psx::input::StockPadBuffers::Layout &pad,
          const ButtonSetup &buttons,
          const OptionsMenu::Layout &options,
          const SoundSettings::Layout &sound,
          std::uint32_t dmaCallbackTable);

private:
  psx::hle::StockVSync vsync_;
  psx::input::StockPadBuffers pad_;
  ButtonSetup buttons_;
  const OptionsMenu::Layout &optionsLayout_;
  const SoundSettings::Layout &soundLayout_;
  OptionsMenu options_;
  psx::hle::StockDmaCallbacks dmaCallbacks_;
  psx::present::GuestWidescreenProjection aspectPolicy_;
};

} // namespace spider
