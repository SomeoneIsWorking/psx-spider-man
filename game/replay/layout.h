// layout.h — where a title keeps what replay interpolation reads. Both games run one engine: the
// routines are the same instructions at other addresses, and Enter Electro's records and camera
// lost 0x18 bytes below +0x60.
#pragma once

#include <array>
#include <cstdint>
#include <span>

namespace spider::replay {

// The game camera. Its update runs inside Render_walk; Camera_buildView, the update's last call,
// derives the view the draw projects through from the eye (+0x4, 20.12) and the shaken orientation
// quaternion (x, y, z, w; 0x1000 = 1), which is the unshaken one with the tick's shake composed
// onto it.
struct CameraLayout {
  std::uint32_t update = 0;
  std::uint32_t buildView = 0;
  std::uint32_t orientation = 0;       // record offset
  std::uint32_t shakenOrientation = 0; // record offset
  // Record offset: the unshaken orientation the update began its easing from.
  std::uint32_t previousOrientation = 0;
  std::uint32_t mode = 0;     // record offset: the behaviour that places the camera
  std::uint32_t timeLeft = 0; // record offset: fields a scripted move still eases for
  std::uint32_t created = 0;  // Camera_create counts each new camera here
  // Quat_slerp(from, to, t 0..0x1000, out) along the shorter arc, and Quat_multiply(out, a, b).
  std::uint32_t slerp = 0;
  std::uint32_t multiply = 0;
};

// An object record's words whose offsets the games do not share, and where its pose comes from.
struct ObjectLayout {
  // The list heads Render_walk draws through ObjectList_draw, in its order; the player's heads its
  // own.
  std::span<const std::uint32_t> lists;
  std::uint32_t turn = 0;      // an articulated record's rotation MATRIX, which its update left
  std::uint32_t animation = 0; // the animation whose integer frame Pose_fetch builds
  std::uint32_t precomputedPose = 0; // pointer to the pose the update left
  // Pose_fetch(record): an articulated record's pose, one posePartBytes entry per part.
  std::uint32_t poseFetch = 0;
  // Bank b's entry is the word at bankPartTables + b * bankStride; its part count the halfword at
  // +bankPartCount.
  std::uint32_t bankPartTables = 0;
};

// The field clock the draw reads, and the copy View_publish keeps of it as of the last draw.
struct ClockLayout {
  std::uint32_t fields = 0;
  std::uint32_t lastDrawn = 0;
};

struct Layout {
  const char *title = "";
  // Render_walk draws the world and the object lists into the OT the frame cleared; OT_compact(ot,
  // orderingTableEntries) then drops its empty entries.
  std::uint32_t renderWalk = 0;
  std::uint32_t orderingTableCompact = 0;
  // Pointer to the current one of two draw buffers.
  std::uint32_t drawBuffer = 0;
  CameraLayout camera;
  ObjectLayout objects;
  ClockLayout clock;
};

// A draw buffer's OT pointer; DrawOTag starts at the table's last entry.
inline constexpr std::uint32_t orderingTableEntries = 0x1000u;
inline constexpr std::uint32_t drawBufferOrderingTable = 0x70u;
inline constexpr std::uint32_t orderingTableHeadOffset = 0x3FFCu;

inline constexpr std::uint32_t cameraEye = 0x4u;
// The camera modes whose eye is a place of their own; in every other mode Camera_steer hangs the
// eye off the followed point.
inline constexpr std::array<std::uint32_t, 4> cameraPlacedModes{4u, 5u, 7u, 0x14u};

// A record links the next at +0x1C, holds its position (20.12) at +0x4, its three 12-bit angles at
// +0x10, its model index at +0x16 and its model bank at +0x1B.
inline constexpr std::uint32_t objectFlags = 0x0u;
inline constexpr std::uint32_t objectPosition = 0x4u;
inline constexpr std::uint32_t objectAngles = 0x10u;
inline constexpr std::uint32_t objectAngleZModel = 0x14u;
inline constexpr std::uint32_t objectBank = 0x18u;
inline constexpr std::uint32_t objectBankByte = 0x1Bu;
inline constexpr std::uint32_t objectNext = 0x1Cu;
// The model's colour (three bytes) and its scale along x, y and z (0x1000 = 1), which the draw
// reads while the flag is set. An explosion grows and fades by them.
inline constexpr std::uint32_t objectColour = 0x20u;
inline constexpr std::uint32_t objectScale = 0x24u;
inline constexpr std::uint32_t objectFlagScaled = 0x200u;
inline constexpr std::uint32_t objectFlagColoured = 0x400u;
// Flag bit 1 marks an articulated record (Model_drawArticulated), which is turned by its rotation
// MATRIX, not by its angles; bit 2, one whose update leaves the pose, so the draw skips Pose_fetch.
inline constexpr std::uint32_t objectFlagArticulated = 0x2u;
inline constexpr std::uint32_t objectFlagPosePrecomputed = 0x4u;
// Records a list holds at most; a longer walk is a broken link.
inline constexpr std::uint32_t objectListLimit = 1024u;

inline constexpr std::uint32_t bankStride = 0x40u;
inline constexpr std::uint32_t bankPartCount = 0x24u;
// A pose entry: a rotation MATRIX's nine halfwords, then its translation's three at +0x12.
inline constexpr std::uint32_t posePartBytes = 0x18u;
// Model_drawArticulated marks visible parts in two 32-bit masks.
inline constexpr std::uint32_t posePartLimit = 64u;

} // namespace spider::replay
