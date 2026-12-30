// stick_camera.h — the player's own camera in both games: the right stick, the mouse and a drag on
// the screen turn the view round Spider-Man.
//
// The game's follow camera hangs its eye off a point near him by a yaw, an elevation and a radius,
// and its player code pulls the yaw behind him every tick. While the player holds the camera, the
// yaw and the elevation are his and the eye is kept inside the walls here. It goes back to the
// game when he left it alone for a while and moves on, and at once for the game's own reasons:
// aiming, looking at an enemy, a scripted camera. RE: spider-man-decomp docs/notes/camera.md.
#pragma once

#include "mouse_look.h"
#include "runtime/collision_ray.h"
#include "title_settings.h"

#include <cstdint>
#include <optional>
#include <span>

class Core;

namespace spider {

class StickCamera {
public:
  struct Layout {
    // Camera_steer(camera): the eye off the followed point by the eased orientation;
    // Camera_follow(camera): the wanted orientation from yaw, elevation and radius;
    // Camera_setYaw(camera, yaw, fields); Quat_slerp(from, to, t, out) and where Camera_steer's one
    // call of it returns; where the level script's call of Camera_setYaw returns;
    // Player_readStick(player); Player_heading(player).
    std::uint32_t steer;
    std::uint32_t follow;
    std::uint32_t setYaw;
    std::uint32_t slerp;
    std::uint32_t steerSlerpReturn;
    std::uint32_t scriptYawReturn;
    std::uint32_t readStick;
    std::uint32_t heading;
    CollisionRay ray;

    // Pointers to the camera and to the player.
    std::uint32_t cameraList;
    std::uint32_t playerList;
    // Words: non-zero while an attract demo plays, and while the pause menu is up.
    std::uint32_t demoPlayback;
    std::uint32_t pauseMenu;
    // Words: the camera's elevation and radius, the fields its yaw still eases for, what is added
    // to the followed point (three), and the flag that makes a ray pass what a camera may.
    std::uint32_t elevation;
    std::uint32_t radius;
    std::uint32_t yawTime;
    std::uint32_t focusOffset;
    std::uint32_t cameraRay;
    // The targeting mode's view angles, up and round, and his heading as Aim_update last saw it.
    std::uint32_t aimPitch;
    std::uint32_t aimYaw;
    std::uint32_t aimHeading;

    // The camera record: the followed point, the eased and the wanted orientation, the eased
    // distance, the yaw halfword and the behaviour mode.
    std::uint32_t focus;
    std::uint32_t orientation;
    std::uint32_t distance;
    std::uint32_t yaw;
    std::uint32_t mode;
    // The modes that end in Camera_follow with the player as their point, and those of them whose
    // eye the game lets through walls (its boss cameras).
    std::span<const std::uint32_t> orbitModes;
    std::span<const std::uint32_t> openModes;

    // The player record.
    std::uint32_t position;
    std::uint32_t surfaceNormal;
    std::uint32_t wallFrame;
    std::uint32_t ceilingFrame;
    std::uint32_t unseen; // the costume that hides him
    std::uint32_t padRecord;
    std::uint32_t controlLock;
    // Non-zero while a level's script plays him, by the drawn yaw.
    std::uint32_t scripted;
    std::uint32_t aiming;
    // The turn under way: the heading it ends at and the fields left of it.
    std::uint32_t turnTarget;
    std::uint32_t turnFields;
    // The stick as Player_readStick leaves it: signed bytes.
    std::uint32_t pushDown;
    std::uint32_t pushRight;
    std::span<const std::uint32_t> aimBlockers;
  };

  // A title session that carries the camera.
  class Owner {
  public:
    virtual StickCamera &stickCamera() = 0;

  protected:
    Owner() = default;
    ~Owner() = default;
    Owner(const Owner &) = default;
    Owner &operator=(const Owner &) = default;
  };

  explicit StickCamera(const Layout &layout) : layout_(layout) {}

  static StickCamera &of(Core &core);
  static void install(Core &core, const Layout &layout);
  static const psx::game::TitleIntSetting &setting();

  // The mouse's and the finger's motion of one pad frame; a tick spans several.
  void mouseMoved(psx::input::MouseMotion motion);
  // Once a tick, before the draw and its in-betweens, which all show what this decides.
  void tick(Core &core);

private:
  struct Angles {
    double yaw = 0.0;       // 4096 a turn, where the eye stands from him
    double elevation = 0.0; // positive above him
  };

  static void steerOverride(Core *core);
  static void followOverride(Core *core);
  static void setYawOverride(Core *core);
  static void slerpOverride(Core *core);
  static void readStickOverride(Core *core);

  [[nodiscard]] psx::input::MouseMotion takeMouse(const Core &core);
  [[nodiscard]] bool orbits(Core &core, std::uint32_t camera) const;
  [[nodiscard]] Angles drawn(Core &core, std::uint32_t camera) const;
  void turn(Core &core, std::uint32_t player, double seconds, psx::input::MouseMotion mouse);
  void letGo(const char *reason, bool gently);
  void confine(Core &core, std::uint32_t camera, double before);
  void aim(Core &core, std::uint32_t player);
  void turnBody(Core &core, std::uint32_t player, double by);

  const Layout &layout_;
  psx::input::MouseMotion moved_;
  psx::input::MouseTurn aimed_;
  bool bodyTurned_ = false;  // the aim turned his body in the last tick
  std::uint64_t taken_ = 0;  // the display field the motion was last taken at
  std::uint64_t ticked_ = 0; // the display field of the last tick
  double seconds_ = 0.0;     // the last tick's length

  bool held_ = false;
  Angles angles_;
  double turning_ = 0.0; // the stick's eased speeds, angle units a second
  double lifting_ = 0.0;
  double rested_ = 0.0; // seconds since the player last touched the camera
  // What is left of the player's elevation after the game took the camera back, 1 to 0.
  double fading_ = 0.0;
  bool floorFound_ = true;
  double below_ = 0.0;  // from him down to a floor
  double eyeLow_ = 0.0; // how low the eye may stand now
  std::uint32_t camera_ = 0;
  std::optional<GuestVec> stood_; // where he was a tick ago
};

} // namespace spider
