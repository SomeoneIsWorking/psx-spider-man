#include "spiderman1/web_zip.h"

#include "spiderman1/session.h"

#include "config_var.h"
#include "core.h"
#include "enhancement_gate.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace spider::spider1 {
namespace {

using namespace web_zip;

psx::config::Var<long> cvWebZip("PSXPORT_SPIDER1_WEB_ZIP", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cvWebZip};
const std::array<const char *, 2> kOffOn{"Off", "On"};
const std::array<psx::game::TitleIntSetting, 1> kSettings{{
    {.id = "web_zip",
     .label = "Web zip up walls (R1)",
     .unit = "",
     .var = &cvWebZip,
     .range = {.min = 0, .max = 1, .step = 1},
     .labels = kOffOn},
}};

// The demo player's pad is a recording; 0x8004DD4C's callers leave it alone too.
constexpr std::uint32_t demoPlayback = 0x800B5778u;

// Six times the crawl, under the mover's 96-unit edge probe per field.
constexpr std::int32_t zipSpeed = crawlSpeed * 6;
// The wall search: coarse then fine steps along the wall, each a ray 256 units into it.
constexpr std::int32_t coarseStep = 128;
constexpr std::int32_t fineStep = 16;
constexpr std::int32_t wallProbeDepth = 0x100;
// Player_update's radius +0xFCC: the crawl rides this far off the surface, so an open top is this
// much past the last wall hit.
constexpr std::int32_t bodyRadius = 0x60;
constexpr std::int32_t shortestZip = 128;
// A crawl that turns first spends frames in place; a stop after motion is collision.
constexpr std::uint32_t turnGrace = 12;
constexpr std::int32_t stallProgress = 4;
constexpr std::uint32_t stallFrames = 2;
constexpr std::uint32_t handPart = 2;

// The guest frame below the caller's: stack arguments, the ray and three vectors.
constexpr std::uint32_t frameBytes = 0xE0u;
constexpr std::uint32_t frameArgument4 = 0x10u;
constexpr std::uint32_t frameArgument5 = 0x14u;
constexpr std::uint32_t frameRay = 0x20u;
constexpr std::uint32_t frameAnchor = frameRay + rayBytes;
constexpr std::uint32_t frameHand = frameAnchor + 0x10u;
constexpr std::uint32_t frameNormal = frameHand + 0x10u;
static_assert(frameNormal + 8u <= frameBytes);

constexpr std::string_view owner = "Spider-Man 1 web zip";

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

// Guest registers a native frame may not leave changed for its caller.
class GuestFrame {
public:
  explicit GuestFrame(Core &core)
      : core_(core), sp_(core.r[psx::cpu::kSp]), ra_(core.r[psx::cpu::kRa]),
        v0_(core.r[psx::cpu::kV0]), v1_(core.r[psx::cpu::kV1]) {
    core.r[psx::cpu::kSp] = sp_ - frameBytes;
  }
  ~GuestFrame() {
    core_.r[psx::cpu::kSp] = sp_;
    core_.r[psx::cpu::kRa] = ra_;
    core_.r[psx::cpu::kV0] = v0_;
    core_.r[psx::cpu::kV1] = v1_;
  }
  GuestFrame(const GuestFrame &) = delete;
  GuestFrame &operator=(const GuestFrame &) = delete;

  std::uint32_t base() const {
    return sp_ - frameBytes;
  }

private:
  Core &core_;
  std::uint32_t sp_;
  std::uint32_t ra_;
  std::uint32_t v0_;
  std::uint32_t v1_;
};

bool crawling(std::uint32_t state) {
  return state == stateIdle || state == stateWalk;
}

} // namespace

void WebZip::install(Core &core) {
  psx::cpu::installNativeOverride(core, playerUpdate, "Spider-Man 1 Player_update", updateOverride);
  psx::cpu::installNativeOverride(
      core, playerReadStick, "Spider-Man 1 Player_readStick", readStickOverride);
  psx::cpu::installNativeOverride(core, bodyMove, "Spider-Man 1 Body_move", moveOverride);
}

std::span<const psx::game::TitleIntSetting> WebZip::settings() {
  return kSettings;
}

void WebZip::updateOverride(Core *core) {
  const std::uint32_t record = core->r[psx::cpu::kA0];
  if (!psx::cpu::callOriginalOrPropagate(*core, playerUpdate)) {
    return;
  }
  const std::uint32_t player = core->mem_r32(playerRecord);
  if (record == player && player != 0u) {
    session(*core).webZip.afterUpdate(*core, player);
  }
}

void WebZip::readStickOverride(Core *core) {
  WebZip &zip = session(*core).webZip;
  const std::uint32_t player = core->r[psx::cpu::kA0];
  if (!zip.active_ || player != zip.player_) {
    (void)psx::cpu::callOriginalOrPropagate(*core, playerReadStick);
    return;
  }
  // Stick up through the decode, so the crawl's own turn, walk and climb rules see a held up.
  const std::uint32_t pad = core->mem_r32(player + padRecord);
  const std::array<std::uint32_t, 4> buttons{padUp, padDown, padLeft, padRight};
  std::array<std::uint8_t, 4> held{};
  for (std::size_t i = 0; i < buttons.size(); ++i) {
    held[i] = core->mem_r8(pad + buttons[i]);
    core->mem_w8(pad + buttons[i], i == 0 ? 1u : 0u);
  }
  const std::uint16_t stick = core->mem_r16(pad + padStickY);
  core->mem_w16(pad + padStickY, 0u);
  const bool returned = psx::cpu::callOriginalOrPropagate(*core, playerReadStick);
  core->mem_w16(pad + padStickY, stick);
  for (std::size_t i = 0; i < buttons.size(); ++i) {
    core->mem_w8(pad + buttons[i], held[i]);
  }
  (void)returned;
}

void WebZip::moveOverride(Core *core) {
  const WebZip &zip = session(*core).webZip;
  const std::uint32_t body = core->r[psx::cpu::kA0];
  if (zip.active_ && body == zip.player_ && core->mem_r32(body + state) == stateWalk) {
    writeVec(*core,
             body + velocity,
             {zip.tangent_.x * zipSpeed, zip.tangent_.y * zipSpeed, zip.tangent_.z * zipSpeed});
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, bodyMove);
}

void WebZip::afterUpdate(Core &core, std::uint32_t player) {
  const std::uint32_t pad = core.mem_r32(player + padRecord);
  const bool r1 = pad != 0u && core.mem_r8(pad + padR1) != 0u;
  const bool pressed = r1 && !r1Before_;
  r1Before_ = r1;
  if (active_) {
    carry(core, player);
    return;
  }
  if (pressed && psx::config::enh_int(cvWebZip) != 0 && core.mem_r32(demoPlayback) == 0u) {
    (void)start(core, player);
  }
}

bool WebZip::start(Core &core, std::uint32_t player) {
  if (!crawling(core.mem_r32(player + state)) || core.mem_r32(player + onWall) == 0u ||
      core.mem_r32(player + wallFrame) == 0u || core.mem_r32(player + webLine) != 0u ||
      core.mem_r32(player + controlLock) != 0u) {
    return false;
  }
  for (const std::uint32_t blocker : zipBlockers) {
    if (core.mem_r32(player + blocker) != 0u) {
      return false;
    }
  }
  const Vec n{core.mem_r16s(player + surfaceNormal),
              core.mem_r16s(player + surfaceNormal + 2u),
              core.mem_r16s(player + surfaceNormal + 4u)};
  if (n.y < wallNormalYMin || n.y > wallNormalYMax) {
    return false;
  }
  // World up (-y) with the wall normal's part removed: straight up the wall.
  Vec t{whole(std::int64_t{n.y} * n.x),
        -0x1000 + whole(std::int64_t{n.y} * n.y),
        whole(std::int64_t{n.y} * n.z)};
  const std::int32_t length = magnitude(t.x, t.y, t.z);
  if (length < 0x100) {
    return false;
  }
  t = {t.x * 0x1000 / length, t.y * 0x1000 / length, t.z * 0x1000 / length};

  GuestFrame frame(core);
  const Vec from = readVec(core, player + position);
  const auto along = [&](std::int32_t units) {
    return Vec{from.x + t.x * units, from.y + t.y * units, from.z + t.z * units};
  };
  // A ledge or ceiling over the wall, as far as Player_zipLine reaches.
  const RayHit over = cast(core, frame.base(), from, along(zipReach));
  std::int32_t limit = zipReach;
  if (over.hit) {
    const Vec d{
        whole(over.point.x - from.x), whole(over.point.y - from.y), whole(over.point.z - from.z)};
    limit = magnitude(d.x, d.y, d.z);
  }
  // The wall's top: the first height whose probe into the wall finds no crawlable surface.
  const auto wallAt = [&](std::int32_t units) {
    const Vec at = along(units);
    return cast(
        core,
        frame.base(),
        at,
        {at.x - n.x * wallProbeDepth, at.y - n.y * wallProbeDepth, at.z - n.z * wallProbeDepth});
  };
  std::int32_t last = 0;
  RayHit lastWall = wallAt(0);
  if (!lastWall.hit) {
    return false;
  }
  bool top = false;
  for (std::int32_t step : {coarseStep, fineStep}) {
    while (last + step <= limit) {
      const RayHit wall = wallAt(last + step);
      if (!wall.hit) {
        top = true;
        break;
      }
      last += step;
      lastWall = wall;
    }
  }
  reach_ = top ? last + bodyRadius : limit;
  if (reach_ < shortestZip) {
    return false;
  }
  anchor_ = over.hit ? over.point : lastWall.point;
  const Vec anchorNormal = over.hit ? over.normal : lastWall.normal;

  // The line Player_zipLine fires: Heap_allocZeroed, WebLine_init, Web_fire.
  const std::uint32_t allocation =
      psx::cpu::callGuestNowResult(core, owner, heapAllocZeroed, 0x138u);
  if (allocation != 0u) {
    const std::uint32_t line = psx::cpu::callGuestNowResult(core, owner, webLineInit, allocation);
    core.mem_w32(player + webLine, line);
    core.mem_w32(line + 0xF4u, core.mem_r32(player + webTint));
    core.mem_w16(line + 0xFEu, 0u);
    core.mem_w8(player + webKind, webKindZip);
    core.mem_w32(player + webFiring, 1u);
    writeVec(core, frame.base() + frameAnchor, anchor_);
    core.mem_w16(frame.base() + frameNormal, static_cast<std::uint16_t>(anchorNormal.x));
    core.mem_w16(frame.base() + frameNormal + 2u, static_cast<std::uint16_t>(anchorNormal.y));
    core.mem_w16(frame.base() + frameNormal + 4u, static_cast<std::uint16_t>(anchorNormal.z));
    core.mem_w32(frame.base() + frameArgument4, 1u);
    core.mem_w32(frame.base() + frameArgument5, frame.base() + frameNormal);
    psx::cpu::callGuestNow(
        core, owner, webFire, player, 0u, zipWebCost, frame.base() + frameAnchor);
    core.mem_w32(player + webFiring, 0u);
    line_ = core.mem_r32(player + webLine);
  }

  active_ = true;
  player_ = player;
  start_ = from;
  tangent_ = t;
  travelled_ = 0;
  frames_ = 0;
  stalled_ = 0;
  lucent::info("webzip",
               "Spider-Man 1 web zip from ({}, {}, {}) up {} units ({})",
               whole(from.x),
               whole(from.y),
               whole(from.z),
               reach_,
               top        ? "wall top"
               : over.hit ? "ledge"
                          : "reach");
  return true;
}

void WebZip::carry(Core &core, std::uint32_t player) {
  if (player != player_) {
    finish(core, player_, "player changed");
    return;
  }
  const std::uint32_t now = core.mem_r32(player + state);
  if (!crawling(now)) {
    finish(core, player, now == 0x2000u ? "climbed over" : "left the crawl");
    return;
  }
  if (psx::config::enh_int(cvWebZip) == 0) {
    finish(core, player, "setting off");
    return;
  }
  if (core.mem_r32(player + onWall) == 0u || core.mem_r32(player + wallFrame) == 0u) {
    finish(core, player, "left the wall");
    return;
  }
  if (core.mem_r32(player + controlLock) != 0u) {
    finish(core, player, "control locked");
    return;
  }
  const Vec at = readVec(core, player + position);
  // Position (20.12) along the unit tangent (0x1000): whole units up the wall.
  const auto travelled = whole(whole(std::int64_t{at.x - start_.x} * tangent_.x +
                                     std::int64_t{at.y - start_.y} * tangent_.y +
                                     std::int64_t{at.z - start_.z} * tangent_.z));
  const std::int32_t progress = travelled - travelled_;
  travelled_ = travelled;
  ++frames_;
  if (travelled_ >= reach_) {
    finish(core, player, "reached");
    return;
  }
  if (travelled_ > 0 || frames_ > turnGrace) {
    stalled_ = progress < stallProgress ? stalled_ + 1u : 0u;
    if (stalled_ >= stallFrames) {
      finish(core, player, "stopped");
      return;
    }
  }
  GuestFrame frame(core);
  aimLine(core, player, frame.base());
}

void WebZip::aimLine(Core &core, std::uint32_t player, std::uint32_t frame) {
  if (line_ == 0u || core.mem_r32(player + webLine) != line_) {
    line_ = 0u;
    return;
  }
  psx::cpu::callGuestNow(core, owner, objectPartPosition, frame + frameHand, player, handPart);
  writeVec(core, frame + frameAnchor, anchor_);
  core.mem_w32(frame + frameArgument4, 0u);
  core.mem_w32(frame + frameArgument5, 0u);
  psx::cpu::callGuestNow(
      core, owner, webLineAim, line_, frame + frameHand, frame + frameAnchor, 0u);
}

void WebZip::finish(Core &core, std::uint32_t player, const char *reason) {
  if (line_ != 0u && player != 0u && core.mem_r32(player + webLine) == line_) {
    GuestFrame frame(core);
    psx::cpu::callGuestNow(core, owner, webLineRelease, line_);
    core.mem_w32(player + webLine, 0u);
  }
  lucent::info("webzip",
               "Spider-Man 1 web zip ended: {} after {} units in {} frames (state {:#x})",
               reason,
               travelled_,
               frames_,
               player != 0u ? core.mem_r32(player + state) : 0u);
  active_ = false;
  line_ = 0u;
  player_ = 0u;
}

WebZip::RayHit WebZip::cast(Core &core, std::uint32_t frame, const Vec &from, const Vec &to) {
  const std::uint32_t ray = frame + frameRay;
  writeVec(core, ray, from);
  writeVec(core, ray + rayEnd, to);
  psx::cpu::callGuestNow(core, owner, rayBegin, ray);
  psx::cpu::callGuestNow(core, owner, rayCast, ray, 1u);
  RayHit hit;
  const std::uint32_t surface = core.mem_r32(ray + raySurface);
  hit.hit = core.mem_r32(ray + rayHit) != 0u &&
            (surface == 0u || (core.mem_r16(surface + surfaceFlags) & surfaceNoZip) == 0u);
  hit.distance = s32(core.mem_r32(ray + rayDistance));
  hit.point = readVec(core, ray + rayPoint);
  hit.normal = {core.mem_r16s(ray + rayNormal),
                core.mem_r16s(ray + rayNormal + 2u),
                core.mem_r16s(ray + rayNormal + 4u)};
  return hit;
}

WebZip::Vec WebZip::readVec(Core &core, std::uint32_t address) {
  return {
      s32(core.mem_r32(address)), s32(core.mem_r32(address + 4u)), s32(core.mem_r32(address + 8u))};
}

void WebZip::writeVec(Core &core, std::uint32_t address, const Vec &v) {
  core.mem_w32(address, static_cast<std::uint32_t>(v.x));
  core.mem_w32(address + 4u, static_cast<std::uint32_t>(v.y));
  core.mem_w32(address + 8u, static_cast<std::uint32_t>(v.z));
}

} // namespace spider::spider1
