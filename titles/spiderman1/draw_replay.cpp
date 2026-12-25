#include "spiderman1/draw_replay.h"

#include "spiderman1/guest_layout.h"
#include "spiderman1/session.h"

#include "core.h"
#include "guest_call.h"
#include "native_dispatch.h"

namespace spider::spider1 {

DrawReplay::DrawReplay() : section_(poses_), sources_{&objects_}, frame_(section_, {}, sources_) {}

void DrawReplay::registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(
      core, renderWalk, "Spider-Man 1 draw replay sample", renderWalkOverride);
  psx::cpu::installNativeOverride(
      core, cameraUpdate, "Spider-Man 1 camera update in a replay", cameraUpdateOverride);
  PoseBlend::registerOverrides(core);
  CameraBlend::registerOverrides(core);
}

void DrawReplay::renderWalkOverride(Core *core) {
  DrawReplay &replay = session(*core).drawReplay;
  if (!replay.frame().replaying()) {
    // The replays blend from the poses the last real draw fetched.
    replay.poses().openPass();
    replay.frame().beforeDraw(*core);
  }
  // A walk that outlives the turn resumes in the next one; the sample is already taken.
  (void)psx::cpu::callOriginalOrPropagate(*core, renderWalk);
}

void DrawReplay::cameraUpdateOverride(Core *core) {
  DrawReplay &replay = session(*core).drawReplay;
  if (!replay.frame().replaying()) {
    (void)psx::cpu::callOriginalOrPropagate(*core, cameraUpdate);
    return;
  }
  // The view is blended from this update's result, so the update follows the tick's own objects:
  // following the blended ones would move the view half of half the way.
  replay.objects_.place(*core, ObjectMotion::Tick::Later);
  psx::cpu::callOriginalToReturn(*core,
                                 cameraUpdate,
                                 psx::cpu::ExecutionBudget::currentTurn(*core),
                                 "Spider-Man 1 camera update");
  replay.objects_.place(*core, ObjectMotion::Tick::Blended);
}

} // namespace spider::spider1
