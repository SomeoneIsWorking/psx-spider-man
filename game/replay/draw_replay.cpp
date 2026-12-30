#include "replay/draw_replay.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"
#include "runtime/stick_camera.h"

#include <cstdlib>
#include <lucent/log.h>

namespace spider::replay {

DrawReplay::DrawReplay(const Layout &layout)
    : layout_(layout), poses_(layout), camera_(layout), section_(layout, poses_),
      objects_(layout.objects), clock_(layout.clock), sources_{&objects_, &clock_},
      frame_(section_, {}, sources_) {}

DrawReplay &DrawReplay::of(Core &core) {
  auto *found =
      core.game != nullptr ? dynamic_cast<Owner *>(core.game->sessionState.get()) : nullptr;
  if (found == nullptr) {
    lucent::error("replay", "a replay owner ran on a Core whose session has no replay");
    std::abort();
  }
  return found->drawReplay();
}

void DrawReplay::registerOverrides(Core &core) {
  const Layout &layout = of(core).layout_;
  psx::cpu::installNativeOverride(
      core, layout.renderWalk, "Spider draw replay sample", renderWalkOverride);
  psx::cpu::installNativeOverride(
      core, layout.camera.update, "Spider camera update in a replay", cameraUpdateOverride);
  psx::cpu::installNativeOverride(
      core, layout.objects.poseFetch, "Spider pose blend", PoseBlend::fetchOverride);
  psx::cpu::installNativeOverride(
      core, layout.camera.buildView, "Spider camera blend", CameraBlend::buildViewOverride);
}

void DrawReplay::report() const {
  camera_.report();
  poses_.report();
}

void DrawReplay::renderWalkOverride(Core *core) {
  DrawReplay &replay = of(*core);
  if (!replay.frame().replaying()) {
    StickCamera::of(*core).tick(*core);
    // The replays blend from the poses the last real draw fetched.
    replay.poses().openPass();
    replay.frame().beforeDraw(*core);
  }
  // A walk that outlives the turn resumes in the next one; the sample is already taken.
  (void)psx::cpu::callOriginalOrPropagate(*core, replay.layout_.renderWalk);
}

void DrawReplay::cameraUpdateOverride(Core *core) {
  DrawReplay &replay = of(*core);
  const std::uint32_t update = replay.layout_.camera.update;
  if (!replay.frame().replaying()) {
    (void)psx::cpu::callOriginalOrPropagate(*core, update);
    return;
  }
  // The view is blended from this update's result, so the update follows the tick's own objects:
  // following the blended ones would move the view half of half the way.
  replay.objects_.place(*core, ObjectMotion::Tick::Later);
  psx::cpu::callOriginalResumingToReturn(
      *core, "Spider camera update", update, core->r[psx::cpu::kRa]);
  if (!replay.camera_.held()) {
    replay.objects_.place(*core, ObjectMotion::Tick::Blended);
  }
}

} // namespace spider::replay
