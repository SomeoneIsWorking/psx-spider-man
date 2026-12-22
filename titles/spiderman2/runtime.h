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
  void reportRun(Core &core) const override;
  // The stage-boundary autosave (StageAutosave) keeps CardAutosave copies.
  bool autosaves() const override {
    return true;
  }
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

private:
  DebugMenu debugMenu_{&DebugMenu::runningWarp<FrameDriver>};
};

} // namespace spider::enterelectro
