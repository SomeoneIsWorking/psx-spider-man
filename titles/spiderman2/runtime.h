#pragma once

#include "runtime/debug_menu.h"
#include "runtime/runtime.h"
#include "spiderman2/frame_driver.h"

namespace spider::enterelectro {

// Spider-Man 2: Enter Electro (SLUS_013.78). Its own crt0 runs from the executable entry under the
// frame driver.
class Runtime final : public spider::Runtime {
public:
  Runtime();

  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  psx::input::KeyLayout keyLayout() const override {
    return enterElectroKeys();
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;
  // In play and on the pause menu; not in a movie, on a comic page or in the front end.
  bool quickSaveReady(Core &core) const override;
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  // The gameplay loop runs at two fields per frame (30 fps).
  bool interpolates() const override {
    return true;
  }
  void reportRun(Core &core) const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

private:
  DebugMenu debugMenu_{&DebugMenu::runningWarp<FrameDriver>};
};

} // namespace spider::enterelectro
