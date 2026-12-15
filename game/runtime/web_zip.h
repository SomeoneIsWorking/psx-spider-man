#pragma once

#include "title_settings.h"

#include <array>
#include <cstdint>

#include <config_var.h>

class Core;

namespace spider {

// RE: spider-man-decomp docs/notes/web-zip.md (both titles).
namespace web_zip {
// What both engines share: the player state machine's one-hot states, the pad record's 16-byte
// button records and analog pair, the collision ray's result words, Player_zipLine's reach, its
// line kind and fluid cost, and the zip arrival test's wall band of the normal's y.
inline constexpr std::uint32_t stateIdle = 0x1u;
inline constexpr std::uint32_t stateWalk = 0x10u;
inline constexpr std::uint32_t stateClimbOver = 0x2000u;
inline constexpr std::uint8_t webKindZip = 8u;
inline constexpr std::uint32_t zipWebCost = 0x80u;

inline constexpr std::uint32_t padR1 = 0x60u;
inline constexpr std::uint32_t padLeft = 0x80u;
inline constexpr std::uint32_t padRight = 0x90u;
inline constexpr std::uint32_t padUp = 0xA0u;
inline constexpr std::uint32_t padDown = 0xB0u;
inline constexpr std::uint32_t padStickY = 0x168u;

// The collision ray: start +0, end +0xC, hit distance +0x40 (world units), hit record +0x68,
// point +0x6C, normal halfwords +0x78, surface +0x80 whose flag halfword +0xE bit 2 refuses a zip.
inline constexpr std::uint32_t rayEnd = 0xCu;
inline constexpr std::uint32_t rayDistance = 0x40u;
inline constexpr std::uint32_t rayHit = 0x68u;
inline constexpr std::uint32_t rayPoint = 0x6Cu;
inline constexpr std::uint32_t rayNormal = 0x78u;
inline constexpr std::uint32_t raySurface = 0x80u;
inline constexpr std::uint32_t surfaceFlags = 0xEu;
inline constexpr std::uint16_t surfaceNoZip = 0x4u;

inline constexpr std::int32_t zipReach = 0xC00;
inline constexpr std::int32_t wallNormalYMin = -0xA28;
inline constexpr std::int32_t wallNormalYMax = 0xD48;
// Player_update's wall crawl speed factor (0x1A against 0x28 on the ground).
inline constexpr std::int32_t crawlSpeed = 0x1A;
// Object_partPosition's part for the web hand.
inline constexpr std::uint32_t handPart = 2u;
} // namespace web_zip

// The web zip mod for both titles: R1 while crawling a wall fires a web line up the wall, and the
// crawl is carried along it at several times its own speed through Body_move, so its surface
// probes stop it at a ledge, a ceiling or a surface it may not cross, and climb it over the top.
class WebZip {
public:
  // Where a title keeps the code, the player record's words and the line's setup.
  struct Layout {
    const char *title;
    psx::config::Var<long> *setting;
    // Non-zero while an attract demo plays its recorded pad; the player record pointer.
    std::uint32_t demoPlayback;
    std::uint32_t playerList;

    // Player_update(player), Player_readStick(player), Body_move(body); Ray_begin(ray),
    // Ray_cast(ray, 1); Heap_allocZeroed(size), WebLine_init(line), Web_fire(player, 0, cost,
    // &anchor, 1, &normal), WebLine_aim(line, &hand, &anchor, 0, 0, 0), WebLine_release(line),
    // Object_partPosition(&out, record, part).
    std::uint32_t playerUpdate;
    std::uint32_t playerReadStick;
    std::uint32_t bodyMove;
    std::uint32_t rayBegin;
    std::uint32_t rayCast;
    std::uint32_t heapAllocZeroed;
    std::uint32_t webLineInit;
    std::uint32_t webFire;
    std::uint32_t webLineAim;
    std::uint32_t webLineRelease;
    std::uint32_t objectPartPosition;

    // The player record: position, velocity, the surface normal halfwords, the wall frame and
    // on-wall words, the line kind byte, the pad record pointer, Web_fire's firing word, the state
    // word, Player_lockControl's countdown and the line pointer. Player_zipLine refuses while a
    // blocker is set, and first clears zipClear (0: nothing).
    std::uint32_t position;
    std::uint32_t velocity;
    std::uint32_t surfaceNormal;
    std::uint32_t wallFrame;
    std::uint32_t onWall;
    std::uint32_t webKind;
    std::uint32_t padRecord;
    std::uint32_t webFiring;
    std::uint32_t state;
    std::uint32_t controlLock;
    std::uint32_t webLine;
    std::array<std::uint32_t, 3> zipBlockers;
    std::uint32_t zipClear;

    // The line Player_zipLine allocates: its size, the player word it copies into it (0: none),
    // then the halfwords it clears (0: none).
    std::uint32_t lineBytes;
    std::uint32_t lineTintFrom;
    std::uint32_t lineTintTo;
    std::array<std::uint32_t, 2> lineClears;

    // Ray_begin's writes end here.
    std::uint32_t rayBytes;
  };

  // A title session that carries the web zip.
  class Owner {
  public:
    virtual WebZip &webZip() = 0;

  protected:
    Owner() = default;
    ~Owner() = default;
    Owner(const Owner &) = default;
    Owner &operator=(const Owner &) = default;
  };

  explicit WebZip(const Layout &layout) : layout_(layout) {}

  static void install(Core &core, const Layout &layout);
  // The Mods row for a title's setting.
  static psx::game::TitleIntSetting setting(psx::config::Var<long> &var);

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

  static WebZip &of(Core &core);
  static void updateOverride(Core *core);
  static void readStickOverride(Core *core);
  static void moveOverride(Core *core);

  void afterUpdate(Core &core, std::uint32_t player);
  bool start(Core &core, std::uint32_t player);
  void fireLine(Core &core, std::uint32_t player, std::uint32_t frame, const Vec &normal);
  void carry(Core &core, std::uint32_t player);
  void finish(Core &core, std::uint32_t player, const char *reason);
  void aimLine(Core &core, std::uint32_t player, std::uint32_t frame);
  RayHit cast(Core &core, std::uint32_t frame, const Vec &from, const Vec &to) const;
  static Vec readVec(Core &core, std::uint32_t address);
  static void writeVec(Core &core, std::uint32_t address, const Vec &v);

  const Layout &layout_;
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

} // namespace spider
