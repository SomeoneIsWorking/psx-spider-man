#include "replay/camera_blend.h"

#include "replay/draw_replay.h"

#include "core.h"
#include "guest_abi.h"
#include "guest_call.h"
#include "motion_set.h"
#include "r3000.h"

#include <algorithm>
#include <cmath>
#include <lucent/log.h>

namespace spider::replay {
namespace {

constexpr std::string_view owner = "Spider camera blend";

// Scratch quaternions on the guest stack, below a saved ra.
constexpr int frameBytes = 0x58;
constexpr GuestFrameSpill kSpills[] = {{psx::cpu::kRa, 0x54}};
constexpr std::uint32_t earlierAt = 0x10u;
constexpr std::uint32_t laterAt = 0x20u;
constexpr std::uint32_t blendedAt = 0x30u;
constexpr std::uint32_t inverseAt = 0x40u;
constexpr std::uint32_t quaternionBytes = 0x10u;
static_assert(inverseAt + quaternionBytes <= 0x54u);

void writeWords(Core &core, std::uint32_t address, std::span<const std::uint32_t> words) {
  for (std::size_t i = 0; i < words.size(); ++i) {
    core.mem_w32(address + 4u * static_cast<std::uint32_t>(i), words[i]);
  }
}

} // namespace

void CameraBlend::report() const {
  lucent::info("replay",
               "{} camera: {} views built blended, {} built as the later tick",
               layout_.title,
               blended_,
               unpaired_);
}

void CameraBlend::buildViewOverride(Core *core) {
  DrawReplay &replay = DrawReplay::of(*core);
  replay.camera().buildView(*core, replay.frame().replaying());
}

CameraBlend::View CameraBlend::read(Core &core, std::uint32_t record) const {
  const std::uint32_t mode = core.mem_r32(record + layout_.camera.mode);
  View view{.record = record,
            .created = core.mem_r32(layout_.camera.created),
            .placed = std::ranges::find(cameraPlacedModes, mode) != cameraPlacedModes.end()};
  for (std::uint32_t i = 0; i < view.eye.size(); ++i) {
    view.eye[i] = core.mem_r32(record + cameraEye + 4u * i);
  }
  for (std::uint32_t i = 0; i < view.orientation.size(); ++i) {
    view.orientation[i] = core.mem_r32(record + layout_.camera.orientation + 4u * i);
  }
  return view;
}

bool CameraBlend::follows(Core &core, const View &now) const {
  if (!drawn_ || drawn_->record != now.record || drawn_->created != now.created) {
    return false;
  }
  if (drawn_->placed != now.placed &&
      (drawn_->placed || core.mem_r32(now.record + layout_.camera.timeLeft) == 0u)) {
    return false;
  }
  if (now.orientation == drawn_->orientation) {
    return true;
  }
  // Quat_slerp negates its start in place to take the shorter arc.
  bool same = true;
  bool negated = true;
  for (std::uint32_t i = 0; i < now.orientation.size(); ++i) {
    const std::uint32_t began =
        core.mem_r32(now.record + layout_.camera.previousOrientation + 4u * i);
    same = same && began == drawn_->orientation[i];
    negated = negated && began == 0u - drawn_->orientation[i];
  }
  return same || negated;
}

void CameraBlend::buildView(Core &core, std::optional<float> replaying) {
  const std::uint32_t record = core.r[psx::cpu::kA0];
  const View now = read(core, record);
  if (!replaying) {
    drawn_ = now;
  } else if (held_ = !follows(core, now); held_) {
    ++unpaired_;
  } else {
    ++blended_;
    blend(core, *drawn_, now, *replaying);
    core.r[psx::cpu::kA0] = record;
  }
  (void)psx::cpu::callOriginalOrPropagate(core, layout_.camera.buildView);
}

void CameraBlend::blend(Core &core, const View &earlier, const View &now, float t) const {
  using psx::present::Motion;
  for (std::uint32_t i = 0; i < now.eye.size(); ++i) {
    core.mem_w32(now.record + cameraEye + 4u * i,
                 psx::present::blendedWord(Motion::Linear, earlier.eye[i], now.eye[i], t));
  }
  const GuestFrame<frameBytes, 1> frame(&core, kSpills);
  const std::uint32_t base = core.r[psx::cpu::kSp];
  writeWords(core, base + earlierAt, earlier.orientation);
  writeWords(core, base + laterAt, now.orientation);
  psx::cpu::callGuestNow(core,
                         owner,
                         layout_.camera.slerp,
                         base + earlierAt,
                         base + laterAt,
                         static_cast<std::uint32_t>(std::lround(t * 0x1000)),
                         base + blendedAt);
  const std::uint32_t shaken = now.record + layout_.camera.shakenOrientation;
  bool shaking = false;
  for (std::uint32_t i = 0; i < now.orientation.size(); ++i) {
    shaking = shaking || core.mem_r32(shaken + 4u * i) != now.orientation[i];
  }
  if (!shaking) {
    for (std::uint32_t i = 0; i < 4u; ++i) {
      core.mem_w32(shaken + 4u * i, core.mem_r32(base + blendedAt + 4u * i));
    }
    return;
  }
  // The tick's shake as a rotation onto the unshaken orientation: shaken * conjugate(unshaken),
  // then onto the blend.
  const std::array<std::uint32_t, 4> conjugate{0u - now.orientation[0],
                                               0u - now.orientation[1],
                                               0u - now.orientation[2],
                                               now.orientation[3]};
  writeWords(core, base + inverseAt, conjugate);
  psx::cpu::callGuestNow(
      core, owner, layout_.camera.multiply, base + laterAt, shaken, base + inverseAt);
  psx::cpu::callGuestNow(
      core, owner, layout_.camera.multiply, shaken, base + laterAt, base + blendedAt);
}

} // namespace spider::replay
