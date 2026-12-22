#pragma once

#include "title_settings.h"

#include <array>
#include <cstdint>
#include <optional>

#include <config_var.h>

class Core;

namespace spider {

// RE: spider-man-decomp docs/notes/web-zip.md (both titles).
namespace web_zip {
// What both engines share: the player state machine's one-hot states, the pad record's 16-byte
// button records (+0 held), the collision ray's result words, the zip's
// animations and the aim marker's colours.
inline constexpr std::uint32_t stateIdle = 0x1u;
inline constexpr std::uint32_t stateWalk = 0x10u;
inline constexpr std::uint32_t stateZip = 0x40000u;

inline constexpr std::uint32_t padR1 = 0x60u;
inline constexpr std::uint32_t padR2 = 0x70u;

// Zip start on a wall, then the flight, which leaves the wall past its frame 0xC, and its loop.
inline constexpr std::uint16_t animWallZip = 0x104u;
inline constexpr std::uint16_t animZipFlight = 0x10Eu;
inline constexpr std::uint16_t animZipFlightLoop = 0x10Fu;
inline constexpr std::int16_t zipLaunchFrame = 0xC;

inline constexpr std::uint32_t markerNone = 0x202080u;
inline constexpr std::uint32_t markerInReach = 0x208020u;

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

// Player_zipLine's reach, and the length of the targeting mode's ray.
inline constexpr std::int32_t zipReach = 0xC00;
inline constexpr std::int32_t aimReach = 0x1000;
// Zip_validate: nearer than this is no zip, and a point this near the player's own surface is on
// it.
inline constexpr std::int32_t shortestHit = 0x10;
inline constexpr std::int32_t ownSurfaceDepth = 0x40;
// The zip arrival test's wall band of the normal's y.
inline constexpr std::int32_t wallNormalYMin = -0xA28;
inline constexpr std::int32_t wallNormalYMax = 0xD48;
} // namespace web_zip

// The web zip mod for both titles, over the game's own zip state: R2 on a wall zips up it, and R1
// in the targeting mode zips to the aimed surface. The game stops, fires the line, flies and lands
// him; the mod names the target and, for a target on the wall he is on (which the game refuses),
// keeps the flight off the surface.
class WebZip {
public:
  // Where a title keeps the code and the player record's words.
  struct Layout {
    const char *title;
    psx::config::Var<long> *setting;
    // Non-zero while an attract demo plays its recorded pad; the player record pointer.
    std::uint32_t demoPlayback;
    std::uint32_t playerList;

    // Player_update(player); Ray_begin(ray), Ray_cast(ray, 1); Zip_validate(player, ray, reach),
    // Swing_validate(player, ray); the R2 tries for a swing and for a zip ahead (player);
    // Anim_set(player, animation, frame, -1).
    std::uint32_t playerUpdate;
    std::uint32_t rayBegin;
    std::uint32_t rayCast;
    std::uint32_t zipValidate;
    std::uint32_t swingValidate;
    std::uint32_t swingTry;
    std::uint32_t zipAheadTry;
    std::uint32_t animSet;

    // The player record: position, velocity, the surface normal halfwords, animation and its
    // frame, the wall frame and on-wall words, the body radius, the pad record pointer, the state
    // word, Player_lockControl's countdown and the line pointer.
    std::uint32_t position;
    std::uint32_t velocity;
    std::uint32_t surfaceNormal;
    std::uint32_t animationFrame;
    std::uint32_t animation;
    std::uint32_t wallFrame;
    std::uint32_t onWall;
    std::uint32_t bodyRadius;
    std::uint32_t padRecord;
    std::uint32_t state;
    std::uint32_t controlLock;
    std::uint32_t webLine;
    // Player_zipLine refuses while one is set; the first is the targeting mode's.
    std::array<std::uint32_t, 3> zipBlockers;

    // The zip state's words: the target point and its normal (three words each), where the zip
    // started, whether it was aimed, and the turn word its callers clear.
    std::uint32_t zipTarget;
    std::uint32_t zipNormal;
    std::uint32_t zipFrom;
    std::uint32_t zipAimed;
    std::uint32_t zipTurn;

    // The targeting mode: its request word, what refuses a request (the view moving in or out, a
    // web object), and the marker's colour.
    std::uint32_t aimRequest;
    std::array<std::uint32_t, 3> aimBlockers;
    std::uint32_t aimMarker;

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

  // A zip along the wall he is on: the landing point on the wall and its normal, and the point
  // off the wall the flight steers for.
  struct AlongWall {
    Vec land;
    Vec landNormal;
    Vec normal;
    Vec steer;
    // Where he was a frame ago in the flight.
    Vec before;
    std::int32_t remaining = 0;
    std::uint32_t frames = 0;
    std::uint32_t stalled = 0;
  };

  static WebZip &of(Core &core);
  static void updateOverride(Core *core);
  static void zipValidateOverride(Core *core);
  static void swingValidateOverride(Core *core);

  bool enabled(Core &core) const;
  void beforeUpdate(Core &core, std::uint32_t player);
  void afterUpdate(Core &core, std::uint32_t player);
  bool aimedInReach(Core &core, std::uint32_t player, const RayHit &hit) const;
  void startUp(Core &core, std::uint32_t player);
  bool gameTakesR2(Core &core, std::uint32_t player) const;
  std::optional<AlongWall>
  planAlong(Core &core, std::uint32_t player, const Vec &land, const Vec &landNormal) const;
  void steer(Core &core, std::uint32_t player);
  void writeTarget(Core &core, std::uint32_t player, const Vec &point, const Vec &normal) const;
  RayHit cast(Core &core, std::uint32_t frame, const Vec &from, const Vec &to) const;
  static RayHit readHit(Core &core, std::uint32_t ray);
  static Vec readVec(Core &core, std::uint32_t address);
  static Vec readNormal(Core &core, std::uint32_t address);
  static void writeVec(Core &core, std::uint32_t address, const Vec &v);

  const Layout &layout_;
  bool r1Before_ = false;
  bool r2Before_ = false;
  bool r2Pressed_ = false;
  // R1 asked for the aimed zip in the Player_update now running.
  bool aimedZip_ = false;
  // The targeting mode's ray in that update met a surface R1 reaches.
  bool aimInReach_ = false;
  std::optional<AlongWall> along_;
};

} // namespace spider
