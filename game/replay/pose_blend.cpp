#include "replay/pose_blend.h"

#include "replay/draw_replay.h"
#include "replay/pose_parts.h"

#include "core.h"
#include "guest_call.h"
#include "resumable_guest_call.h"

#include <algorithm>
#include <lucent/log.h>

namespace spider::replay {

void PoseBlend::openPass() {
  drawn_.swap(drawing_);
  drawing_.clear();
}

void PoseBlend::restore(Core &core) {
  for (auto it = written_.rbegin(); it != written_.rend(); ++it) {
    core.mem_w16(it->first, it->second);
  }
  written_.clear();
}

void PoseBlend::report() const {
  lucent::info("replay",
               "{} fetched poses (records without a precomputed pose): {} drawn blended, {} drawn "
               "as the later "
               "tick",
               layout_.title,
               blended_,
               unpaired_);
}

const PoseBlend::Pose *PoseBlend::drawnPose(std::uint32_t record) const {
  const auto found = std::ranges::find(drawn_, record, &Pose::record);
  return found == drawn_.end() ? nullptr : &*found;
}

void PoseBlend::fetch(Core &core, std::optional<float> replaying) {
  const std::uint32_t record = core.r[psx::cpu::kA0];
  // A record's first fetch of an animation unpacks all its frames: a long one takes several fields.
  psx::cpu::callOriginalResumingToReturn(core,
                                         "Spider pose",
                                         layout_.objects.poseFetch,
                                         core.r[psx::cpu::kRa],
                                         psx::cpu::kResumeToExitTurns);
  const std::uint32_t pose = core.r[psx::cpu::kV0];
  const std::uint32_t parts = posePartCount(core, layout_.objects, record);
  if (parts == 0u || parts > posePartLimit) {
    return;
  }
  Pose later{.record = record,
             .animation = core.mem_r16(record + layout_.objects.animation),
             .bank = core.mem_r8(record + objectBankByte),
             .halves = readPose(core, {.address = pose, .parts = parts})};
  if (!replaying) {
    if (std::ranges::find(drawing_, record, &Pose::record) == drawing_.end()) {
      drawing_.push_back(std::move(later));
    }
    return;
  }
  const float t = *replaying;
  const Pose *earlier = drawnPose(record);
  if (earlier == nullptr || earlier->animation != later.animation || earlier->bank != later.bank ||
      earlier->halves.size() != later.halves.size()) {
    ++unpaired_;
    return;
  }
  ++blended_;
  const std::vector<std::uint16_t> blended = blendPose(earlier->halves, later.halves, t);
  for (std::uint32_t i = 0; i < blended.size(); ++i) {
    written_.emplace_back(pose + 2u * i, later.halves[i]);
    core.mem_w16(pose + 2u * i, blended[i]);
  }
}

void PoseBlend::fetchOverride(Core *core) {
  DrawReplay &replay = DrawReplay::of(*core);
  replay.poses().fetch(*core, replay.frame().replaying());
}

} // namespace spider::replay
