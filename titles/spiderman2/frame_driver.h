#pragma once

#include "game_runtime.h"
#include "runtime/level_warp.h"
#include "spiderman2/guest_facts.h"

#include <cstdint>

class Core;
class Game;

namespace spider::enterelectro {

// One host step is one budgeted guest turn and one presentation fence. The turn ends at a libetc
// VSync wait, at a Field_spin (the gameplay loop's frame wait a two-field wait, its idle wait
// dropped), or when a field's worth of cycles is spent; it delivers the fields the wait
// asked for or the guest clock reached, each clocking the SPU, and presents if the guest called
// submitFrame inside it.
class FrameDriver final : public psx::game::FrameDriver {
public:
  explicit FrameDriver(Game &game);

  void installOverrides();
  void stepFrame(Core &core, uint32_t frame) override;

  [[nodiscard]] uint64_t presentedFrames() const;
  [[nodiscard]] uint64_t waitedFields() const;
  [[nodiscard]] uint64_t fields() const;
  // The level warp, raised from the gameplay loop's frame wait.
  LevelWarp &levelWarp() {
    return warp_;
  }
  // Whether the player's own level runs: the gameplay loop came round last, and no demo plays.
  [[nodiscard]] bool inPlay(Core &core) const;

private:
  static void submitFrame(Core *core);
  static void spinFields(Core *core);

  Game &game_;
  LevelWarp warp_{levelWarpLayout};
  bool entered_ = false;
  bool submitted_ = false;
  bool inPlay_ = false;
  uint64_t presentedFrames_ = 0;
  uint64_t waitedFields_ = 0;
  uint64_t fields_ = 0;
};

} // namespace spider::enterelectro
