#pragma once

#include "title_settings.h"

#include <array>
#include <cstdint>
#include <span>

class Core;

namespace spider::spider1 {

// RE: spider-man-decomp docs/notes/web-zip.md (SLUS_008.75).
namespace web_zip {
// Player_update(player): the per-frame state machine; Player_readStick decodes the pad into the
// stick bytes +0xF4D/+0xF4E; Body_move integrates velocity +0x60 through the crawl's surface
// probes and collision.
inline constexpr std::uint32_t playerUpdate = 0x8003EC34u;
inline constexpr std::uint32_t playerReadStick = 0x8004AB30u;
inline constexpr std::uint32_t bodyMove = 0x800368D4u;
// Ray_begin(ray) then Ray_cast(ray, 1): the collision ray Player_zipLine 0x8004DD4C casts.
inline constexpr std::uint32_t rayBegin = 0x80072CF4u;
inline constexpr std::uint32_t rayCast = 0x80075310u;
// Heap_allocZeroed(size), WebLine_init(line), Web_fire(player, 0, cost, &anchor, 1, &normal),
// WebLine_aim(line, &hand, &anchor, 0, 0, 0), WebLine_release(line), Object_partPosition(&out,
// record, part).
inline constexpr std::uint32_t heapAllocZeroed = 0x80058CE4u;
inline constexpr std::uint32_t webLineInit = 0x800217A8u;
inline constexpr std::uint32_t webFire = 0x80052B20u;
inline constexpr std::uint32_t webLineAim = 0x800218E0u;
inline constexpr std::uint32_t webLineRelease = 0x80021B88u;
inline constexpr std::uint32_t objectPartPosition = 0x80073E18u;
inline constexpr std::uint32_t playerRecord = 0x800B5268u;

// The player record.
inline constexpr std::uint32_t position = 0x4u;
inline constexpr std::uint32_t velocity = 0x60u;
inline constexpr std::uint32_t surfaceNormal = 0xA4u;
inline constexpr std::uint32_t webTint = 0x5ECu;
inline constexpr std::uint32_t wallFrame = 0x8F8u;
inline constexpr std::uint32_t webKind = 0x918u;
inline constexpr std::uint32_t onWall = 0xBC4u;
inline constexpr std::uint32_t padRecord = 0xF28u;
inline constexpr std::uint32_t webFiring = 0xF2Cu;
inline constexpr std::uint32_t state = 0xF3Cu;
// Player_lockControl 0x8004FAF0 (level script op 0xA3) counts this down; Player_readStick reads no
// stick while it is set.
inline constexpr std::uint32_t controlLock = 0xF38u;
inline constexpr std::uint32_t webLine = 0xF8Cu;
// Player_zipLine refuses while any of these is set.
inline constexpr std::array<std::uint32_t, 3> zipBlockers{0x900u, 0xF68u, 0x548u};
inline constexpr std::uint32_t stateIdle = 0x1u;
inline constexpr std::uint32_t stateWalk = 0x10u;
// Web_fire's line kind for a zip line, and its web fluid cost.
inline constexpr std::uint8_t webKindZip = 8u;
inline constexpr std::uint32_t zipWebCost = 0x80u;

// The pad record at +0xF28: 16-byte button records (held byte at +0), the analog stick pair the
// stick decode reads while the pad reports ID 0x73.
inline constexpr std::uint32_t padR1 = 0x60u;
inline constexpr std::uint32_t padLeft = 0x80u;
inline constexpr std::uint32_t padRight = 0x90u;
inline constexpr std::uint32_t padUp = 0xA0u;
inline constexpr std::uint32_t padDown = 0xB0u;
inline constexpr std::uint32_t padStickY = 0x168u;
inline constexpr std::uint32_t padStickX = 0x169u;

// The collision ray: start +0, end +0xC, hit distance +0x40 (world units), hit record +0x68,
// point +0x6C, normal halfwords +0x78, surface +0x80 whose flag halfword +0xE bit 2 refuses a zip.
inline constexpr std::uint32_t rayBytes = 0x90u;
inline constexpr std::uint32_t rayEnd = 0xCu;
inline constexpr std::uint32_t rayDistance = 0x40u;
inline constexpr std::uint32_t rayHit = 0x68u;
inline constexpr std::uint32_t rayPoint = 0x6Cu;
inline constexpr std::uint32_t rayNormal = 0x78u;
inline constexpr std::uint32_t raySurface = 0x80u;
inline constexpr std::uint32_t surfaceFlags = 0xEu;
inline constexpr std::uint16_t surfaceNoZip = 0x4u;

// Player_zipLine's reach (world units) and the zip line's arrival test's wall band of the normal's
// y: below it a floor, above it a ceiling.
inline constexpr std::int32_t zipReach = 0xC00;
inline constexpr std::int32_t wallNormalYMin = -0xA28;
inline constexpr std::int32_t wallNormalYMax = 0xD48;
// Player_update's wall crawl speed factor (0x1A against 0x28 on the ground).
inline constexpr std::int32_t crawlSpeed = 0x1A;
} // namespace web_zip

// R1 while crawling a wall: a web line up the wall, and the crawl carried along it at several
// times its own speed through Body_move, so its surface probes stop it at a ledge, a ceiling or a
// surface it may not cross, and climb it over the top.
class WebZip {
public:
  static void install(Core &core);
  static std::span<const psx::game::TitleIntSetting> settings();

private:
  struct Vec {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
  };
  struct RayHit {
    bool hit = false;
    std::int32_t distance = 0;
    Vec point;
    Vec normal;
  };

  static void updateOverride(Core *core);
  static void readStickOverride(Core *core);
  static void moveOverride(Core *core);

  void afterUpdate(Core &core, std::uint32_t player);
  bool start(Core &core, std::uint32_t player);
  void carry(Core &core, std::uint32_t player);
  void finish(Core &core, std::uint32_t player, const char *reason);
  void aimLine(Core &core, std::uint32_t player, std::uint32_t frame);
  static RayHit cast(Core &core, std::uint32_t frame, const Vec &from, const Vec &to);
  static Vec readVec(Core &core, std::uint32_t address);
  static void writeVec(Core &core, std::uint32_t address, const Vec &v);

  bool active_ = false;
  bool r1Before_ = false;
  std::uint32_t player_ = 0;
  std::uint32_t line_ = 0;
  Vec start_;
  Vec tangent_;
  Vec anchor_;
  std::int32_t reach_ = 0;
  std::int32_t travelled_ = 0;
  std::uint32_t frames_ = 0;
  std::uint32_t stalled_ = 0;
};

} // namespace spider::spider1
