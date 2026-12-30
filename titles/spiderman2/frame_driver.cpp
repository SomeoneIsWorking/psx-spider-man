#include "spiderman2/frame_driver.h"

#include "core.h"
#include "execution/guest_execution.h"
#include "execution_control.h"
#include "execution_exit.h"
#include "game.h"
#include "guest_call.h"
#include "logic_frame.h"
#include "native_dispatch.h"
#include "spiderman2/guest_facts.h"

#include <cstdlib>
#include <lucent/log.h>

namespace spider::enterelectro {

FrameDriver::FrameDriver(Game &game) : game_(game) {}

void FrameDriver::installOverrides() {
  psx::cpu::installNativeOverride(
      game_.core, submitFrameAddress, "Spider-Man 2 submitFrame", submitFrame);
  psx::cpu::installNativeOverride(game_.core, fieldSpin, "Spider-Man 2 Field_spin", spinFields);
}

void FrameDriver::spinFields(Core *core) {
  // The idle wait runs only when no field passed during the work; the frame wait counts it.
  if (core->r[4] == 0 || core->r[31] == gameLoopIdleWaitReturn) {
    return;
  }
  psx::frame::Timing &timing = core->game->timing;
  FrameDriver &driver = core->game->frameDriverAs<FrameDriver>();
  driver.inPlay_ = core->r[31] == gameLoopFrameWaitReturn;
  if (driver.inPlay_) {
    // The gameplay frame as one wait of two fields from the last frame's, or the edges its work
    // crossed and one more.
    timing.noteVSyncWait(gameLoopFieldsPerFrame);
  } else {
    timing.noteFieldSpin(core->r[4]);
  }
  psx::cpu::requestExecutionExit(*core, psx::cpu::ExecutionExitReason::FrameBoundary);
}

void FrameDriver::submitFrame(Core *core) {
  FrameDriver &driver = core->game->frameDriverAs<FrameDriver>();
  if (!psx::cpu::callOriginalOrPropagate(*core, submitFrameAddress)) {
    return;
  }
  // The field this turn ends on presents it; the guest's own VBlank wait owns the cadence.
  driver.submitted_ = true;
}

void FrameDriver::stepFrame(Core &core, uint32_t frame) {
  submitted_ = false;
  // A turn that ended in the gameplay loop's frame wait has built and drawn its frame; the loop
  // leaves on the mode word once the wait returns.
  const bool gameplayFrame = entered_ && core.pc == gameLoopFrameWaitReturn;
  warp_.apply(core, gameplayFrame);
  // The first turn enters crt0 at the executable entry admission left in pc.
  const psx::cpu::ExecutionResult result =
      gameplayFrame ? executeGameplayFrame(core, psx::cpu::dispatchGuestUntilExitNow)
      : entered_    ? psx::cpu::dispatchGuestUntilExitNow(core, core.pc)
                    : psx::cpu::dispatchGuestNow(core, core.pc);
  entered_ = true;
  const bool fieldPassed =
      result.reason == psx::cpu::ExecutionExitReason::FrameBoundary ||
      (result.reason == psx::cpu::ExecutionExitReason::BudgetExhausted && result.cycles != 0);
  if (!fieldPassed) {
    lucent::error("frame", "Spider-Man 2 guest turn {} cannot continue", frame);
    reportExecutionResult(core, result, "Spider-Man 2");
    game_.presentation.commitUnpresented();
    game_.run.requestEnd();
    return;
  }
  if (submitted_) {
    ++presentedFrames_;
  } else {
    // No submit this field: the display rescans the last submitted frame.
    ++waitedFields_;
    lucent::debug("frame",
                  "Spider-Man 2 turn {} waited a field at 0x{:08X} ({})",
                  frame,
                  result.guestPc,
                  psx::cpu::executionExitName(result.reason));
  }
  // The replaced VSync(n), or every field edge a turn that ran out of budget crossed.
  const std::uint32_t fields = game_.timing.takeStepFields();
  if (loadCover.spinning(core) || loadCover.inCapture(core.pc)) {
    game_.presentation.commitUnpresented(core, static_cast<int>(fields));
  } else {
    game_.presentation.commit(&core, static_cast<int>(fields));
  }
  for (std::uint32_t field = 0; field < fields; ++field) {
    game_.spu_audio.frame();
  }
  fields_ += fields;
  // libpad polls on every VBlank; a submitted frame also starts the next logic frame, which
  // services the pad itself.
  if (submitted_) {
    psx::frame::LogicFrame::begin(game_, game_.timing.logicFrame + 1u);
  } else {
    game_.pad.serviceFrame();
  }
}

bool FrameDriver::inPlay(Core &core) const {
  return inPlay_ && core.mem_r32(levelWarpLayout.modeState) == 0u &&
         core.mem_r32(levelWarpLayout.demoPlayback) == 0u;
}

uint64_t FrameDriver::presentedFrames() const {
  return presentedFrames_;
}

uint64_t FrameDriver::waitedFields() const {
  return waitedFields_;
}

uint64_t FrameDriver::fields() const {
  return fields_;
}

} // namespace spider::enterelectro
