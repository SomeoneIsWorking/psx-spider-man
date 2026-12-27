#pragma once

#include "runtime/debug_menu.h"
#include "runtime/runtime.h"
#include "spiderman1/frame_driver.h"
#include "stock_libcd.h"
#include "stock_libgte.h"

class Core;

namespace spider::spider1 {

// Spider-Man (SLUS_008.75): crt0 replay and retail main as host turns, the stock libgte/libcd/DMA
// bindings, and the overlay loader's CD reads as code modules.
class Runtime final : public spider::Runtime {
public:
  Runtime();

  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }
  // The overlay loader streams code through the stock CdRead; each read inside its heap is an
  // image.
  void stockCdReadLanded(Core &core, const psx::cd::StockReadLanding &landing) override;
  // The gameplay loop runs at two fields per frame (30 fps).
  bool interpolates() const override {
    return true;
  }
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  psx::input::KeyLayout keyLayout() const override {
    return spiderMan1Keys();
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;
  // In play and on the pause menu; not in a movie, on a comic page or in the front end.
  bool quickSaveReady(Core &core) const override;
  bool skippable(Core &core) const override;
  void reportRun(Core &core) const override;

private:
  psx::hle::StockLibgte libgte_;
  // The data-ready interrupt belongs to the guest's own source-2 handler 0x8008DA24: libstr's ready
  // callback 0x800860B4 calls CdReady 0x8008CBC4, which needs the response that handler stages.
  psx::cd::StockLibcd libcd_;
  DebugMenu debugMenu_{&DebugMenu::runningWarp<FrameDriver>};
};

} // namespace spider::spider1
