#include "runtime/stick_camera.h"

#include "camera_stick.h"
#include "config_var.h"
#include "core.h"
#include "enhancement_gate.h"
#include "field_rate.h"
#include "game.h"
#include "guest_abi.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "resumable_guest_call.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <string_view>
#include <utility>

namespace spider {
namespace {

psx::config::Var<long> cvStickCamera("PSXPORT_SPIDER_STICK_CAMERA", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cvStickCamera};
const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "stick_camera",
                                          .label = "Right-stick camera",
                                          .unit = "",
                                          .var = &cvStickCamera,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn,
                                          .preset = psx::game::presetModern(0, 1)};

constexpr std::string_view kOwner = "Spider stick camera";

constexpr double kTurn = 4096.0;
constexpr double kDegree = kTurn / 360.0;
constexpr double kFixed = 4096.0; // 20.12

// A full push: a turn in under two seconds.
constexpr double kTurnSpeed = 210.0 * kDegree;
constexpr double kLiftSpeed = 130.0 * kDegree;
constexpr double kSpeedEase = 0.05; // seconds the view takes to pick up the stick's speed
constexpr double kMouseStepsPerCount = 1.0;
// How long the player leaves the camera alone, moving on, before the game takes it back.
constexpr double kGrace = 1.5;
constexpr double kFade = 0.6;       // the way back to the game's elevation
constexpr double kLimitEase = 0.12; // into a new surface's limits
constexpr double kLetOut = 0.3;     // back to the full distance after a wall
constexpr std::int32_t kMovingUnits = 2;
constexpr std::int32_t kPlacedUnits = 0x400; // a tick's move that is no move but a new place
// A quarter second of fields: no played tick takes that long.
constexpr std::uint64_t kUnreadFields = 15;

// Where the eye may stand: on a wall not behind it, on a ceiling not above it.
constexpr double kHighest = 74.0 * kDegree;
constexpr double kLowest = -70.0 * kDegree;
// The eye goes no lower than the floor under him lets it at the full distance; past that only the
// view tilts up, as far as it still shows him.
constexpr double kOffFloor = 60.0;
constexpr double kTiltsUp = 20.0 * kDegree;
constexpr double kHighestCeiling = -4.0 * kDegree;
constexpr double kAcrossWall = 72.0 * kDegree;

// The picture's corners at the eye, as far as a wall must stay off it.
constexpr double kAside = 56.0;
constexpr double kAbove = 40.0;
constexpr double kOffWall = 28.0;
constexpr double kNearest = 16.0;
// Nearer than this the game draws him see-through.
constexpr double kSeeThroughUnits = 200.0;
constexpr std::uint16_t kFlagSeeThrough = 0x800u;

constexpr double kAimLimit = 1023.0;
constexpr std::uint8_t kPush = 0x7Fu;

constexpr std::uint32_t padL1 = 0x40u;
constexpr std::uint32_t padL2 = 0x50u;
constexpr std::uint32_t padStickDown = 0x168u;
constexpr std::uint32_t padStickRight = 0x169u;

constexpr int frameBytes = 0xC8;
constexpr std::uint32_t frameRay = 0x18u;
static_assert(frameRay + CollisionRay::kBytes <= 0xB8u);
constexpr GuestFrameSpill kSpills[] = {
    {psx::cpu::kRa, 0xB8}, {psx::cpu::kV0, 0xBC}, {psx::cpu::kV1, 0xC0}};
using RayFrame = GuestFrame<frameBytes, 3>;

struct Direction {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

double wrapped(double angle) {
  return angle - kTurn * std::round(angle / kTurn);
}

double radians(double angle) {
  return angle * 2.0 * std::numbers::pi / kTurn;
}

double angleOf(double radian) {
  return radian * kTurn / (2.0 * std::numbers::pi);
}

double eased(double seconds, double over) {
  return 1.0 - std::exp(-seconds / over);
}

double signedWord(Core &core, std::uint32_t address) {
  return static_cast<std::int32_t>(core.mem_r32(address));
}

void writeWord(Core &core, std::uint32_t address, double value) {
  core.mem_w32(address, static_cast<std::uint32_t>(std::lround(value)));
}

std::uint32_t angleWord(double angle) {
  return static_cast<std::uint32_t>(std::lround(angle)) & 0xFFFu;
}

GuestVec along(const GuestVec &from, const Direction &way, double units) {
  const auto step = [&](std::int32_t at, double part) {
    return at + static_cast<std::int32_t>(std::lround(part * units * kFixed));
  };
  return {step(from.x, way.x), step(from.y, way.y), step(from.z, way.z)};
}

// The orientation's turned x, y or z axis; the quaternion x, y, z, w as Quat_toMatrix takes it.
Direction column(Core &core, std::uint32_t orientation, int axis) {
  const auto part = [&](std::uint32_t i) {
    return signedWord(core, orientation + 4u * i) / kFixed;
  };
  const double x = part(0);
  const double y = part(1);
  const double z = part(2);
  const double w = part(3);
  switch (axis) {
  case 0:
    return {1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y - w * z), 2.0 * (x * z + w * y)};
  case 1:
    return {2.0 * (x * y + w * z), 1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z - w * x)};
  default:
    return {2.0 * (x * z - w * y), 2.0 * (y * z + w * x), 1.0 - 2.0 * (x * x + y * y)};
  }
}

Direction towardEye(Core &core, std::uint32_t orientation) {
  const Direction ahead = column(core, orientation, 2);
  return {-ahead.x, -ahead.y, -ahead.z};
}

double apart(const GuestVec &a, const GuestVec &b) {
  return std::hypot((a.x - b.x) / kFixed, (a.y - b.y) / kFixed, (a.z - b.z) / kFixed);
}

psx::input::CameraLook stick(const Core &core) {
  if (psx::config::enh_int(cvStickCamera) == 0) {
    return {};
  }
  const psx::input::CameraLook look = core.game->pad.cameraStick();
  // Finer near the middle, the same at a full push.
  const double fine = std::sqrt(std::min(1.0, std::hypot(look.x, look.y)));
  return {.x = look.x * fine, .y = look.y * fine};
}

} // namespace

StickCamera &StickCamera::of(Core &core) {
  auto *found =
      core.game != nullptr ? dynamic_cast<Owner *>(core.game->sessionState.get()) : nullptr;
  if (found == nullptr) {
    lucent::error("camera", "the stick camera ran on a Core whose session has none");
    std::abort();
  }
  return found->stickCamera();
}

void StickCamera::install(Core &core, const Layout &layout) {
  using psx::cpu::installNativeOverride;
  installNativeOverride(core, layout.steer, "Spider Camera_steer", steerOverride);
  installNativeOverride(core, layout.follow, "Spider Camera_follow", followOverride);
  installNativeOverride(core, layout.setYaw, "Spider Camera_setYaw", setYawOverride);
  installNativeOverride(core, layout.slerp, "Spider Quat_slerp", slerpOverride);
  installNativeOverride(core, layout.readStick, "Spider Player_readStick", readStickOverride);
}

const psx::game::TitleIntSetting &StickCamera::setting() {
  return kSetting;
}

void StickCamera::mouseMoved(psx::input::MouseMotion motion) {
  moved_.x += motion.x;
  moved_.y += motion.y;
}

// Motion gathered while nothing read it (a scene, a load) must not turn the view after.
psx::input::MouseMotion StickCamera::takeMouse(const Core &core) {
  const std::uint64_t now = core.game->timing.displayField();
  const psx::input::MouseMotion moved = std::exchange(moved_, {});
  return now - std::exchange(taken_, now) > kUnreadFields ? psx::input::MouseMotion{} : moved;
}

bool StickCamera::orbits(Core &core, std::uint32_t camera) const {
  return camera != 0u && core.mem_r32(layout_.demoPlayback) == 0u &&
         std::ranges::find(layout_.orbitModes, core.mem_r32(camera + layout_.mode)) !=
             layout_.orbitModes.end();
}

StickCamera::Angles StickCamera::drawn(Core &core, std::uint32_t camera) const {
  const Direction eye = towardEye(core, camera + layout_.orientation);
  return {.yaw = angleOf(std::atan2(eye.x, eye.z)),
          .elevation = angleOf(std::asin(std::clamp(-eye.y, -1.0, 1.0)))};
}

void StickCamera::letGo(const char *reason, bool gently) {
  if (held_) {
    lucent::debug("camera", "the game has the camera back: {}", reason);
  }
  fading_ = gently && held_ ? 1.0 : 0.0;
  held_ = false;
  turning_ = 0.0;
  lifting_ = 0.0;
}

void StickCamera::tick(Core &core) {
  const Layout &l = layout_;
  const std::uint64_t now = core.game->timing.displayField();
  const std::uint64_t fields = now - std::exchange(ticked_, now);
  seconds_ = static_cast<double>(std::min(fields, kUnreadFields)) * 1000.0 /
             psx::frame::FIELD_RATE_NTSC_MILLIHZ;
  const psx::input::MouseMotion mouse = takeMouse(core);
  if (core.mem_r32(l.pauseMenu) != 0u) {
    return;
  }
  const std::uint32_t camera = core.mem_r32(l.cameraList);
  const std::uint32_t player = core.mem_r32(l.playerList);
  if (player == 0u || !orbits(core, camera) || std::exchange(camera_, camera) != camera) {
    letGo("its own camera", false);
    stood_.reset();
    return;
  }
  const GuestVec stands = readGuestVec(core, player + l.position);
  const double went = stood_ ? apart(stands, *stood_) : 0.0;
  // Some arenas' floors no ray finds: one he does not sink through is there all the same.
  if (stood_ && stood_->y == stands.y && !floorFound_ && core.mem_r32(player + l.wallFrame) == 0u &&
      core.mem_r32(player + l.ceilingFrame) == 0u) {
    below_ = 0.0;
  }
  stood_ = stands;
  const double lowest =
      std::min(1.0, std::max(0.0, below_ - kOffFloor) / std::max(1.0, signedWord(core, l.radius)));
  eyeLow_ += (-angleOf(std::asin(lowest)) - eyeLow_) * eased(seconds_, kLimitEase);
  if (went > kPlacedUnits) {
    letGo("he was put elsewhere", false);
  }

  const bool locked =
      core.mem_r32(player + l.controlLock) != 0u || core.mem_r32(player + l.scripted) != 0u;
  const psx::input::CameraLook look = locked ? psx::input::CameraLook{} : stick(core);
  const bool touched =
      !locked && (look.x != 0.0 || look.y != 0.0 || mouse.x != 0.0 || mouse.y != 0.0);
  if (touched && !held_) {
    angles_ = drawn(core, camera);
    held_ = true;
    fading_ = 0.0;
    lucent::debug("camera", "the player has the camera");
  }
  rested_ = touched ? 0.0 : rested_ + seconds_;
  if (held_ && (locked || (rested_ >= kGrace && went > kMovingUnits))) {
    letGo(locked ? "a scene" : "left alone", true);
  }
  if (!held_) {
    fading_ *= 1.0 - eased(seconds_, kFade);
    if (fading_ < 0.01) {
      fading_ = 0.0;
    }
    return;
  }
  turn(core, player, seconds_, locked ? psx::input::MouseMotion{} : mouse);
  core.mem_w16(camera + l.yaw, static_cast<std::uint16_t>(angleWord(angles_.yaw)));
  core.mem_w32(l.yawTime, 0u);
}

void StickCamera::turn(Core &core,
                       std::uint32_t player,
                       double seconds,
                       psx::input::MouseMotion mouse) {
  const Layout &l = layout_;
  const psx::input::CameraLook look = stick(core);
  const double pickUp = eased(seconds, kSpeedEase);
  turning_ += (look.x * kTurnSpeed - turning_) * pickUp;
  // Looking up takes the eye down.
  lifting_ += (-look.y * kLiftSpeed - lifting_) * pickUp;
  const Angles before = angles_;
  angles_.yaw += turning_ * seconds + mouse.x * kMouseStepsPerCount;
  angles_.elevation += lifting_ * seconds + mouse.y * kMouseStepsPerCount;

  // A limit stops the player's own push; a view a new surface finds outside it eases in.
  const double ease = eased(seconds, kLimitEase);
  const auto within = [ease](double was, double wanted, double low, double high) {
    if (wanted > high) {
      return was <= high ? high : std::min(was, wanted) + (high - std::min(was, wanted)) * ease;
    }
    if (wanted < low) {
      return was >= low ? low : std::max(was, wanted) + (low - std::max(was, wanted)) * ease;
    }
    return wanted;
  };
  const bool wall = core.mem_r32(player + l.wallFrame) != 0u;
  const bool ceiling = !wall && core.mem_r32(player + l.ceilingFrame) != 0u;
  angles_.elevation = within(before.elevation,
                             angles_.elevation,
                             std::max(kLowest, eyeLow_ - kTiltsUp),
                             ceiling ? kHighestCeiling : kHighest);
  const GuestVec normal = readGuestNormal(core, player + l.surfaceNormal);
  if (wall && (normal.x != 0 || normal.z != 0)) {
    const double out = angleOf(std::atan2(normal.x, normal.z));
    angles_.yaw =
        out +
        within(wrapped(before.yaw - out), wrapped(angles_.yaw - out), -kAcrossWall, kAcrossWall);
  }
  angles_.yaw = wrapped(angles_.yaw);
}

// Camera_follow turns these into the orientation the view goes to.
void StickCamera::followOverride(Core *core) {
  const StickCamera &own = of(*core);
  const Layout &l = own.layout_;
  const std::uint32_t camera = core->r[psx::cpu::kA0];
  if (own.held_ && own.orbits(*core, camera)) {
    core->mem_w16(camera + l.yaw, static_cast<std::uint16_t>(angleWord(own.angles_.yaw)));
    core->mem_w32(l.elevation, angleWord(own.angles_.elevation));
  } else if (own.fading_ > 0.0 && own.orbits(*core, camera)) {
    const double games = wrapped(signedWord(*core, l.elevation));
    core->mem_w32(l.elevation, angleWord(games + (own.angles_.elevation - games) * own.fading_));
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, l.follow);
}

// Camera_steer goes a quarter of the way to the wanted orientation each tick; the player's own turn
// is shown at once. The orientation it begins from stays the last drawn one, so no in-between takes
// the turn for a cut.
void StickCamera::slerpOverride(Core *core) {
  const StickCamera &own = of(*core);
  if (own.held_ && core->r[psx::cpu::kRa] == own.layout_.steerSlerpReturn &&
      own.orbits(*core, core->mem_r32(own.layout_.cameraList))) {
    core->r[psx::cpu::kA2] = 0x1000u;
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, own.layout_.slerp);
}

void StickCamera::steerOverride(Core *core) {
  StickCamera &own = of(*core);
  const Layout &l = own.layout_;
  const std::uint32_t camera = core->r[psx::cpu::kA0];
  const double before = signedWord(*core, camera + l.distance);
  psx::cpu::callOriginalResumingToReturn(*core, kOwner, l.steer, core->r[psx::cpu::kRa]);
  if (!own.orbits(*core, camera)) {
    return;
  }
  const bool open =
      psx::config::enh_int(cvStickCamera) != 0 &&
      std::ranges::find(l.openModes, core->mem_r32(camera + l.mode)) != l.openModes.end();
  if (own.held_ || own.fading_ > 0.0 || open) {
    own.confine(*core, camera, before);
  }
}

// Puts the eye as far out as the walls let the whole picture be: at once in, slowly back out.
void StickCamera::confine(Core &core, std::uint32_t camera, double before) {
  const Layout &l = layout_;
  const std::uint32_t orientation = camera + l.orientation;
  const Angles view = drawn(core, camera);
  const double rise = radians(std::max(view.elevation, eyeLow_));
  const double round = radians(view.yaw);
  const Direction out{
      std::sin(round) * std::cos(rise), -std::sin(rise), std::cos(round) * std::cos(rise)};
  const Direction side = column(core, orientation, 0);
  const Direction up = column(core, orientation, 1);
  const GuestVec body = readGuestVec(core, camera + l.focus);
  const GuestVec offset = readGuestVec(core, l.focusOffset);
  const GuestVec from{body.x + offset.x, body.y + offset.y, body.z + offset.z};

  const double radius = signedWord(core, l.radius);
  const double reach = radius + kOffWall;
  double room = radius;
  {
    const RayFrame frame(&core, kSpills);
    const std::uint32_t ray = core.r[psx::cpu::kSp] + frameRay;
    core.mem_w32(l.cameraRay, 1u);
    constexpr std::array<std::array<double, 2>, 5> kCorners{
        {{0.0, 0.0}, {-kAside, -kAbove}, {kAside, -kAbove}, {-kAside, kAbove}, {kAside, kAbove}}};
    const auto look = [&](const GuestVec &start, const GuestVec &to) {
      if (const CollisionRay::Hit hit = l.ray(core, kOwner, ray, start, to); hit.hit) {
        room = std::min(room, hit.distance * reach / apart(start, to) - kOffWall);
      }
    };
    const GuestVec eye = along(from, out, reach);
    for (const auto &[aside, above] : kCorners) {
      look(from, along(along(eye, side, aside), up, above));
    }
    look(body, eye); // a low wall that would hide all of him but his head
    const CollisionRay::Hit floor =
        l.ray(core, kOwner, ray, from, along(from, {0.0, 1.0, 0.0}, radius));
    floorFound_ = floor.hit;
    below_ = floor.hit ? floor.distance : radius;
    core.mem_w32(l.cameraRay, 0u);
  }
  room = std::max(room, kNearest);
  const double distance =
      room <= before ? room
                     : std::min(room, before + (room - before) * eased(seconds_, kLetOut) + 1.0);
  writeWord(core, camera + l.distance, distance);
  writeGuestVec(core, camera + 0x4u, along(from, out, distance));

  const std::uint32_t player = core.mem_r32(l.playerList);
  const std::uint16_t flags = core.mem_r16(player);
  const bool seeThrough = distance < kSeeThroughUnits || core.mem_r32(player + l.unseen) != 0u;
  core.mem_w16(
      player,
      static_cast<std::uint16_t>(seeThrough ? flags | kFlagSeeThrough : flags & ~kFlagSeeThrough));
}

// The game turns the view at once for the targeting mode (L1), for its look at an enemy (L2) and
// from a level's script; its other calls pull the view behind him.
void StickCamera::setYawOverride(Core *core) {
  StickCamera &own = of(*core);
  const Layout &l = own.layout_;
  if (own.held_) {
    if (core->r[psx::cpu::kRa] == l.scriptYawReturn) {
      own.letGo("a script", true);
    } else if ((core->r[psx::cpu::kA2] & 0xFFFFu) == 0u) {
      const std::uint32_t player = core->mem_r32(l.playerList);
      const std::uint32_t pad = player != 0u ? core->mem_r32(player + l.padRecord) : 0u;
      if (pad != 0u && (core->mem_r8(pad + padL1) != 0u || core->mem_r8(pad + padL2) != 0u)) {
        own.letGo("aiming or looking at an enemy", true);
      }
    }
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, l.setYaw);
}

// In the targeting mode the left stick turns the view, and so do the right one and the mouse.
void StickCamera::readStickOverride(Core *core) {
  StickCamera &own = of(*core);
  const Layout &l = own.layout_;
  const std::uint32_t player = core->r[psx::cpu::kA0];
  if (player != 0u && player == core->mem_r32(l.playerList) &&
      core->mem_r32(player + l.aiming) != 0u && core->mem_r32(player + l.controlLock) == 0u &&
      core->mem_r32(player + l.scripted) == 0u &&
      std::ranges::none_of(l.aimBlockers, [&](std::uint32_t word) {
        return core->mem_r32(player + word) != 0u;
      })) {
    own.aim(*core, player);
  } else {
    own.bodyTurned_ = false;
  }
  psx::cpu::callOriginalResumingToReturn(*core, kOwner, l.readStick, core->r[psx::cpu::kRa]);
  // Player_update ends a standing player's turn while both of its pushes are nought; the least push
  // keeps the turn and moves nothing.
  if (own.bodyTurned_ && core->mem_r8(player + l.pushDown) == 0u &&
      core->mem_r8(player + l.pushRight) == 0u) {
    core->mem_w8(player + l.pushRight, 1u);
  }
}

void StickCamera::aim(Core &core, std::uint32_t player) {
  const Layout &l = layout_;
  const std::uint32_t pad = core.mem_r32(player + l.padRecord);
  if (pad == 0u || core.mem_r8(pad + padStickDown) != 0u ||
      core.mem_r8(pad + padStickRight) != 0u) {
    return;
  }
  const psx::input::CameraLook look = stick(core);
  const auto pushed = [](double by) {
    return static_cast<std::uint8_t>(static_cast<std::int8_t>(std::lround(by * kPush)));
  };
  const psx::input::MouseSteps mouse = aimed_.take(takeMouse(core), kMouseStepsPerCount);
  // Moves an angle by the mouse and returns what went past its limit.
  const auto turned = [&](std::uint32_t word, std::int32_t by) {
    if (by == 0) {
      return 0.0;
    }
    const double wanted = signedWord(core, word) + by;
    const double within = std::clamp(wanted, -kAimLimit, kAimLimit);
    writeWord(core, word, within);
    return wanted - within;
  };
  if (std::exchange(bodyTurned_, false)) {
    // Aim_update takes a turn of the body off the angle to keep the view still; this one is the
    // view's.
    core.mem_w16(
        l.aimHeading,
        static_cast<std::uint16_t>(psx::cpu::callGuestNowResult(core, kOwner, l.heading, player)));
  }
  (void)turned(l.aimPitch, mouse.y);
  if (const double past = turned(l.aimYaw, mouse.x); past != 0.0) {
    turnBody(core, player, past);
  }
  core.mem_w8(pad + padStickDown, pushed(-look.y));
  core.mem_w8(pad + padStickRight, pushed(look.x));
}

// The game turns his body for a view past the edge too, over several fields; the mouse has already
// said how far, so the turn ends in this tick.
void StickCamera::turnBody(Core &core, std::uint32_t player, double by) {
  const Layout &l = layout_;
  const double heading = psx::cpu::callGuestNowResult(core, kOwner, l.heading, player);
  const double way = core.mem_r32(player + l.ceilingFrame) != 0u ? -by : by;
  core.mem_w32(player + l.turnTarget, angleWord(heading + way));
  core.mem_w32(player + l.turnFields, 1u);
  bodyTurned_ = true;
}

} // namespace spider
