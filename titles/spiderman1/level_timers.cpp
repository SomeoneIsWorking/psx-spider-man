#include "spiderman1/level_timers.h"

#include "spiderman1/guest_layout.h"

#include "core.h"
#include "execution_control.h"
#include "native_dispatch.h"

#include <cstdint>

namespace spider::spider1 {
namespace {

constexpr std::uint32_t kTimerUpdate = 0x8003E5BCu;
constexpr std::uint32_t kTickFields = 0x80u;  // the fields of this tick
constexpr std::uint32_t kWaitFields = 0x22Cu; // left of the script's wait
constexpr std::uint32_t kWaitTicks = 0x234u;  // then whole ticks before the script goes on

} // namespace

void LevelTimers::install(Core &core) {
  psx::cpu::installNativeOverride(core, kTimerUpdate, "Spider level timer", update);
}

void LevelTimers::update(Core *core) {
  const std::uint32_t timer = core->r[4];
  const std::uint32_t player = core->mem_r32(playerList);
  const bool scripted = player != 0u && core->mem_r32(player + webZipLayout.scripted) != 0u;
  const std::uint32_t wait = core->mem_r32(timer + kWaitFields);
  // Set before the call: the original clears it when the scene is skipped, and may free the object.
  if (scripted && wait != 0u && wait <= core->mem_r32(timer + kTickFields) &&
      core->mem_r32(timer + kWaitTicks) == 0u) {
    core->mem_w32(timer + kWaitTicks, 1u);
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, kTimerUpdate);
}

} // namespace spider::spider1
