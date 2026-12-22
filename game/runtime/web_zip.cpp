#include "runtime/web_zip.h"

#include "config_var.h"
#include "core.h"
#include "enhancement_gate.h"
#include "game.h"
#include "guest_abi.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace spider {
namespace {

using namespace web_zip;

const std::array<const char *, 2> kOffOn{"Off", "On"};

// The wall search: coarse then fine steps along the wall, each a ray 256 units into it.
constexpr std::int32_t coarseStep = 128;
constexpr std::int32_t fineStep = 16;
constexpr std::int32_t wallProbeDepth = 0x100;
constexpr std::int32_t shortestZip = 128;
// The flight steers for a point this much nearer the wall than he is, so the game's arrival test
// (past the target's plane) stays false until he is there.
constexpr std::int32_t planeMargin = 8;
// The game lands him on the target once he is within 0x80 of it, so in flight the target is this
// far past the end.
constexpr std::int32_t steerPast = 0x200;
// A flight that gains less than this for this many frames is blocked, and lands where it is.
constexpr std::int32_t stallProgress = 4;
constexpr std::uint32_t stallFrames = 4;

// The guest frame below the caller's: stack arguments and a ray slot for either title's ray.
constexpr int frameBytes = 0xC8;
constexpr std::uint32_t frameRay = 0x18u;
constexpr std::uint32_t raySlot = 0xA0u;
static_assert(frameRay + raySlot <= 0xB8u);
// ra and the caller's v0/v1 above the scratch.
constexpr GuestFrameSpill kSpills[] = {
    {psx::cpu::kRa, 0xB8}, {psx::cpu::kV0, 0xBC}, {psx::cpu::kV1, 0xC0}};
using ZipFrame = GuestFrame<frameBytes, 3>;

constexpr std::string_view owner = "Spider web zip";

std::int32_t s32(std::uint32_t word) {
  return static_cast<std::int32_t>(word);
}

std::int32_t isqrt(std::uint64_t value) {
  std::uint64_t root = 0;
  for (std::uint64_t bit = std::uint64_t{1} << 62u; bit != 0; bit >>= 2u) {
    if (value >= root + bit) {
      value -= root + bit;
      root = (root >> 1u) + bit;
    } else {
      root >>= 1u;
    }
  }
  return static_cast<std::int32_t>(root);
}

// 20.12 fixed point to whole units.
std::int32_t whole(std::int64_t fixed) {
  return static_cast<std::int32_t>(fixed / 0x1000);
}

std::int32_t magnitude(std::int64_t x, std::int64_t y, std::int64_t z) {
  return isqrt(static_cast<std::uint64_t>(x * x + y * y + z * z));
}

} // namespace

void WebZip::install(Core &core, const Layout &layout) {
  if (layout.rayBytes > raySlot) {
    lucent::error("webzip",
                  "{}: a {}-byte ray does not fit the web zip's frame",
                  layout.title,
                  layout.rayBytes);
    std::abort();
  }
  psx::cpu::installNativeOverride(
      core, layout.playerUpdate, "Spider Player_update", updateOverride);
  psx::cpu::installNativeOverride(
      core, layout.zipValidate, "Spider Zip_validate", zipValidateOverride);
  psx::cpu::installNativeOverride(
      core, layout.swingValidate, "Spider Swing_validate", swingValidateOverride);
}

psx::game::TitleIntSetting WebZip::setting(psx::config::Var<long> &var) {
  return {.id = "web_zip",
          .label = "Web zip up walls (R2) and aimed (L1 + R1)",
          .unit = "",
          .var = &var,
          .range = {.min = 0, .max = 1, .step = 1},
          .labels = kOffOn};
}

WebZip &WebZip::of(Core &core) {
  auto *found =
      core.game != nullptr ? dynamic_cast<Owner *>(core.game->sessionState.get()) : nullptr;
  if (found == nullptr) {
    lucent::error("webzip", "the web zip ran on a Core whose session has none");
    std::abort();
  }
  return found->webZip();
}

void WebZip::updateOverride(Core *core) {
  WebZip &zip = of(*core);
  const std::uint32_t record = core->r[psx::cpu::kA0];
  const bool player = record != 0u && record == core->mem_r32(zip.layout_.playerList);
  if (player) {
    zip.beforeUpdate(*core, record);
    core->r[psx::cpu::kA0] = record; // its ray calls take the argument registers
  }
  if (!psx::cpu::callOriginalOrPropagate(*core, zip.layout_.playerUpdate)) {
    return;
  }
  if (player) {
    zip.afterUpdate(*core, record);
  }
}

// The targeting mode asks this of every surface its ray meets, then Swing_validate; with R1's
// request in, only a zip may answer.
void WebZip::zipValidateOverride(Core *core) {
  WebZip &zip = of(*core);
  const std::uint32_t player = core->r[psx::cpu::kA0];
  const std::uint32_t ray = core->r[psx::cpu::kA1];
  if (!psx::cpu::callOriginalOrPropagate(*core, zip.layout_.zipValidate)) {
    return;
  }
  if (player != core->mem_r32(zip.layout_.playerList) ||
      core->mem_r32(player + zip.layout_.zipBlockers[0]) == 0u || !zip.enabled(*core)) {
    return;
  }
  zip.aimInReach_ = zip.aimedInReach(*core, player, readHit(*core, ray));
  if (zip.aimedZip_) {
    core->r[psx::cpu::kV0] = zip.aimInReach_ ? 1u : 0u;
  }
}

void WebZip::swingValidateOverride(Core *core) {
  const WebZip &zip = of(*core);
  if (zip.aimedZip_) {
    core->r[psx::cpu::kV0] = 0u;
    return;
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, zip.layout_.swingValidate);
}

// An attract demo's pad is a recording.
bool WebZip::enabled(Core &core) const {
  return psx::config::enh_int(*layout_.setting) != 0 && core.mem_r32(layout_.demoPlayback) == 0u;
}

void WebZip::beforeUpdate(Core &core, std::uint32_t player) {
  const Layout &l = layout_;
  aimedZip_ = false;
  aimInReach_ = false;
  steer(core, player);
  // The pad record's own edge stays set until something takes it, so an old press would count.
  const std::uint32_t pad = core.mem_r32(player + l.padRecord);
  const auto held = [&](std::uint32_t button) {
    return pad != 0u && core.mem_r8(pad + button) != 0u;
  };
  const bool r1 = held(padR1);
  const bool r2 = held(padR2);
  const bool r1Pressed = r1 && !r1Before_;
  r2Pressed_ = r2 && !r2Before_;
  r1Before_ = r1;
  r2Before_ = r2;
  if (!r1Pressed || !enabled(core) || core.mem_r32(player + l.zipBlockers[0]) == 0u ||
      core.mem_r32(player + l.state) != stateIdle ||
      std::ranges::any_of(l.aimBlockers, [&](std::uint32_t word) {
        return core.mem_r32(player + word) != 0u;
      })) {
    return;
  }
  aimedZip_ = true;
  core.mem_w32(player + l.aimRequest, 1u);
}

void WebZip::afterUpdate(Core &core, std::uint32_t player) {
  const Layout &l = layout_;
  if (aimedZip_) {
    aimedZip_ = false;
    if (core.mem_r32(player + l.state) != stateZip) {
      return;
    }
    const Vec target = readVec(core, player + l.zipTarget);
    along_ = planAlong(core, player, target, readVec(core, player + l.zipNormal));
    lucent::info("webzip",
                 "{} aimed zip to ({}, {}, {}){}",
                 l.title,
                 whole(target.x),
                 whole(target.y),
                 whole(target.z),
                 along_ ? " along his wall" : "");
    return;
  }
  if (core.mem_r32(player + l.zipBlockers[0]) != 0u) {
    if (aimInReach_ && core.mem_r32(player + l.aimMarker) == markerNone) {
      core.mem_w32(player + l.aimMarker, markerInReach);
    }
    return;
  }
  if (r2Pressed_ && enabled(core)) {
    startUp(core, player);
  }
}

// A surface that takes a web, as far as the targeting mode's ray goes; one on the wall he is on
// needs room for a zip and nothing standing out of the wall between.
bool WebZip::aimedInReach(Core &core, std::uint32_t player, const RayHit &hit) const {
  if (!hit.hit || hit.distance <= shortestHit || hit.distance >= aimReach) {
    return false;
  }
  if (core.mem_r32(player + layout_.onWall) == 0u) {
    return true;
  }
  const std::optional<AlongWall> along = planAlong(core, player, hit.point, hit.normal);
  if (!along) {
    return true;
  }
  if (along->remaining < shortestZip) {
    return false;
  }
  const ZipFrame frame(&core, kSpills);
  return !cast(core, core.r[psx::cpu::kSp], readVec(core, player + layout_.position), along->steer)
              .hit;
}

// The flight to a point on the surface he is on; nothing when the point is off it, where the
// game's own flight serves.
std::optional<WebZip::AlongWall>
WebZip::planAlong(Core &core, std::uint32_t player, const Vec &land, const Vec &landNormal) const {
  const Layout &l = layout_;
  if (core.mem_r32(player + l.onWall) == 0u) {
    return std::nullopt;
  }
  const Vec at = readVec(core, player + l.position);
  const Vec n = readNormal(core, player + l.surfaceNormal);
  // How far he is off the target's plane, in whole units.
  const std::int32_t off =
      whole(std::int64_t{whole(at.x - land.x)} * n.x + std::int64_t{whole(at.y - land.y)} * n.y +
            std::int64_t{whole(at.z - land.z)} * n.z);
  const std::int32_t radius = core.mem_r16(player + l.bodyRadius);
  if (off < radius - ownSurfaceDepth || off > radius + ownSurfaceDepth) {
    return std::nullopt;
  }
  const std::int32_t lift = off - planeMargin;
  AlongWall along{.land = land, .landNormal = landNormal, .normal = n};
  along.steer = {land.x + n.x * lift, land.y + n.y * lift, land.z + n.z * lift};
  along.remaining = magnitude(
      whole(along.steer.x - at.x), whole(along.steer.y - at.y), whole(along.steer.z - at.z));
  return along;
}

// R2 on a wall. Clinging still, the game has tried its own swing and zip ahead in this update;
// crawling it tries neither, so they are tried here first, as if he had stopped.
bool WebZip::gameTakesR2(Core &core, std::uint32_t player) const {
  const Layout &l = layout_;
  if (core.mem_r32(player + l.state) != stateWalk) {
    return false;
  }
  const Vec velocity = readVec(core, player + l.velocity);
  core.mem_w32(player + l.state, stateIdle);
  writeVec(core, player + l.velocity, {});
  if (psx::cpu::callGuestNowResult(core, owner, l.swingTry, player) != 0u ||
      psx::cpu::callGuestNowResult(core, owner, l.zipAheadTry, player) != 0u) {
    return true;
  }
  core.mem_w32(player + l.state, stateWalk);
  writeVec(core, player + l.velocity, velocity);
  return false;
}

void WebZip::startUp(Core &core, std::uint32_t player) {
  const Layout &l = layout_;
  const auto refuse = [&](const char *reason) {
    lucent::debug("webzip", "{} no zip up the wall: {}", l.title, reason);
  };
  const std::uint32_t state = core.mem_r32(player + l.state);
  if ((state != stateIdle && state != stateWalk) || core.mem_r32(player + l.onWall) == 0u ||
      core.mem_r32(player + l.wallFrame) == 0u || core.mem_r32(player + l.webLine) != 0u ||
      core.mem_r32(player + l.controlLock) != 0u ||
      std::ranges::any_of(l.zipBlockers, [&](std::uint32_t word) {
        return core.mem_r32(player + word) != 0u;
      })) {
    refuse("he is not still or crawling on a wall, or something holds him");
    return;
  }
  const Vec n = readNormal(core, player + l.surfaceNormal);
  if (n.y < wallNormalYMin || n.y > wallNormalYMax) {
    refuse("the surface is no wall");
    return;
  }
  // World up (-y) with the wall normal's part removed: straight up the wall.
  Vec t{whole(std::int64_t{n.y} * n.x),
        -0x1000 + whole(std::int64_t{n.y} * n.y),
        whole(std::int64_t{n.y} * n.z)};
  const std::int32_t length = magnitude(t.x, t.y, t.z);
  if (length < 0x100) {
    refuse("the wall has no way up");
    return;
  }
  t = {t.x * 0x1000 / length, t.y * 0x1000 / length, t.z * 0x1000 / length};

  const ZipFrame frame(&core, kSpills);
  const std::uint32_t scratch = core.r[psx::cpu::kSp];
  if (gameTakesR2(core, player)) {
    return;
  }
  const Vec from = readVec(core, player + l.position);
  const auto along = [&](std::int32_t units) {
    return Vec{from.x + t.x * units, from.y + t.y * units, from.z + t.z * units};
  };
  // A ledge or ceiling over the wall: he stops a body short of it.
  const RayHit over = cast(core, scratch, from, along(zipReach));
  std::int32_t limit = zipReach;
  if (over.hit) {
    limit = over.distance - 2 * core.mem_r16(player + l.bodyRadius);
  }
  // The wall's top: the first height whose probe into the wall finds no crawlable surface.
  const auto wallAt = [&](std::int32_t units) {
    const Vec at = along(units);
    return cast(
        core,
        scratch,
        at,
        {at.x - n.x * wallProbeDepth, at.y - n.y * wallProbeDepth, at.z - n.z * wallProbeDepth});
  };
  std::int32_t last = 0;
  RayHit wall = wallAt(0);
  if (!wall.hit) {
    refuse("there is no wall under him");
    return;
  }
  for (const std::int32_t step : {coarseStep, fineStep}) {
    while (last + step <= limit) {
      const RayHit next = wallAt(last + step);
      if (!next.hit) {
        break;
      }
      last += step;
      wall = next;
    }
  }
  if (last < shortestZip) {
    refuse("the way up is too short");
    return;
  }
  std::optional<AlongWall> plan = planAlong(core, player, wall.point, wall.normal);
  if (!plan) {
    refuse("the wall bends away");
    return;
  }

  writeTarget(core, player, wall.point, wall.normal);
  writeVec(core, player + l.zipFrom, from);
  core.mem_w32(player + l.zipAimed, 0u);
  core.mem_w32(player + l.zipTurn, 0u);
  writeVec(core, player + l.velocity, {});
  psx::cpu::callGuestNow(core, owner, l.animSet, player, animWallZip, 0u, 0xFFFFFFFFu);
  core.mem_w32(player + l.state, stateZip);
  along_ = plan;
  lucent::info("webzip",
               "{} web zip from ({}, {}, {}) up {} units{}",
               l.title,
               whole(from.x),
               whole(from.y),
               whole(from.z),
               last,
               over.hit ? " to a ledge" : "");
}

// Before each update of a zip along his own wall. The line is fired at the wall; once he is off,
// the state steers for a point clear of it, and at the end he is put there with the landing point
// back in place, so the game's arrival test lands him on it.
void WebZip::steer(Core &core, std::uint32_t player) {
  const Layout &l = layout_;
  if (!along_) {
    return;
  }
  AlongWall &along = *along_;
  const auto done = [&](const char *reason) {
    lucent::info("webzip",
                 "{} zip along the wall: {} with {} units left after {} frames",
                 l.title,
                 reason,
                 along.remaining,
                 along.frames);
    along_.reset();
  };
  if (core.mem_r32(player + l.state) != stateZip) {
    done("left the zip");
    return;
  }
  const std::uint16_t animation = core.mem_r16(player + l.animation);
  if (animation != animZipFlightLoop &&
      (animation != animZipFlight || core.mem_r16s(player + l.animationFrame) <= zipLaunchFrame)) {
    return;
  }
  const Vec at = readVec(core, player + l.position);
  const Vec &to = along.steer;
  const std::int32_t remaining =
      magnitude(whole(to.x - at.x), whole(to.y - at.y), whole(to.z - at.z));
  const bool gained = along.remaining - remaining >= stallProgress;
  // The launch frame itself has not moved him yet.
  along.stalled = gained || along.frames == 0u ? 0u : along.stalled + 1u;
  along.remaining = remaining;
  const Vec moved = along.frames == 0u
                        ? Vec{}
                        : Vec{at.x - along.before.x, at.y - along.before.y, at.z - along.before.z};
  along.before = at;
  ++along.frames;
  // The game moves him before its arrival test, so the last frame starts one frame's flight short.
  const std::int32_t step = magnitude(whole(moved.x), whole(moved.y), whole(moved.z));
  if (along.frames > 1u && remaining <= std::max(step, planeMargin)) {
    writeVec(core, player + l.position, {to.x - moved.x, to.y - moved.y, to.z - moved.z});
    writeTarget(core, player, along.land, along.landNormal);
    done("landed");
    return;
  }
  if (along.stalled >= stallFrames) {
    const ZipFrame frame(&core, kSpills);
    const Vec &n = along.normal;
    const RayHit under = cast(
        core,
        core.r[psx::cpu::kSp],
        at,
        {at.x - n.x * wallProbeDepth, at.y - n.y * wallProbeDepth, at.z - n.z * wallProbeDepth});
    if (under.hit) {
      writeTarget(core, player, under.point, under.normal);
    }
    done(under.hit ? "blocked, landed there" : "blocked off the wall");
    return;
  }
  const auto past = [remaining](std::int32_t end, std::int32_t now) {
    return static_cast<std::int32_t>(
        end + ((std::int64_t{end} - now) * steerPast / std::max(remaining, 1)));
  };
  writeTarget(core, player, {past(to.x, at.x), past(to.y, at.y), past(to.z, at.z)}, along.normal);
}

void WebZip::writeTarget(Core &core,
                         std::uint32_t player,
                         const Vec &point,
                         const Vec &normal) const {
  writeVec(core, player + layout_.zipTarget, point);
  writeVec(core, player + layout_.zipNormal, normal);
}

WebZip::RayHit WebZip::cast(Core &core, std::uint32_t frame, const Vec &from, const Vec &to) const {
  const std::uint32_t ray = frame + frameRay;
  writeVec(core, ray, from);
  writeVec(core, ray + rayEnd, to);
  psx::cpu::callGuestNow(core, owner, layout_.rayBegin, ray);
  psx::cpu::callGuestNow(core, owner, layout_.rayCast, ray, 1u);
  return readHit(core, ray);
}

// A surface that refuses a web is no hit.
WebZip::RayHit WebZip::readHit(Core &core, std::uint32_t ray) {
  RayHit hit;
  const std::uint32_t surface = core.mem_r32(ray + raySurface);
  hit.hit = core.mem_r32(ray + rayHit) != 0u &&
            (surface == 0u || (core.mem_r16(surface + surfaceFlags) & surfaceNoZip) == 0u);
  hit.distance = s32(core.mem_r32(ray + rayDistance));
  hit.point = readVec(core, ray + rayPoint);
  hit.normal = readNormal(core, ray + rayNormal);
  return hit;
}

WebZip::Vec WebZip::readVec(Core &core, std::uint32_t address) {
  return {
      s32(core.mem_r32(address)), s32(core.mem_r32(address + 4u)), s32(core.mem_r32(address + 8u))};
}

WebZip::Vec WebZip::readNormal(Core &core, std::uint32_t address) {
  return {core.mem_r16s(address), core.mem_r16s(address + 2u), core.mem_r16s(address + 4u)};
}

void WebZip::writeVec(Core &core, std::uint32_t address, const Vec &v) {
  core.mem_w32(address, static_cast<std::uint32_t>(v.x));
  core.mem_w32(address + 4u, static_cast<std::uint32_t>(v.y));
  core.mem_w32(address + 8u, static_cast<std::uint32_t>(v.z));
}

} // namespace spider
