// object_motion.h — the object lists' motion in a replay: each record's position, angles, scale and
// colour, and the pose its update precomputed, paired by its address, model and bank while it stays
// on a list.
#pragma once

#include "replay/layout.h"

#include "gte_control.h"
#include "motion_set.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace spider::replay {

class ObjectMotion final : public psx::present::MotionSource {
public:
  explicit ObjectMotion(const ObjectLayout &layout) : layout_(layout) {}

  [[nodiscard]] const char *name() const override {
    return "objects";
  }
  void sample(Core &core) override;
  psx::present::MotionCount write(psx::present::GuestRedraw &redraw, float t) const override;
  // The records' placing words as the replay blended them, or as the later tick left them: the
  // camera's update runs inside the draw and follows the tick's objects, and its own result is what
  // gets blended (CameraBlend).
  enum class Tick : std::uint8_t { Blended, Later };
  void place(Core &core, Tick tick) const;

private:
  struct Placed {
    std::uint32_t address = 0;
    std::uint32_t blended = 0;
    std::uint32_t later = 0;
  };
  void put(psx::present::GuestRedraw &redraw, const Placed &word) const;
  // The scale's x and y word, then z's with the halfword above it.
  using Scale = std::array<std::uint32_t, 2>;
  struct Object {
    std::uint32_t record = 0;
    // +0x4, +0x8, +0xC, then the angle words +0x10 and +0x14 (whose high half is the model), then
    // the bank word.
    std::array<std::uint32_t, 6> words{};
    std::optional<Scale> scale;
    std::optional<std::uint32_t> colour;
    // An articulated record's turn.
    std::optional<psx::gte::RotationWords> turn;
    // The precomputed pose's address and halfwords; none while the record fetches its pose in the
    // draw.
    std::uint32_t pose = 0;
    std::vector<std::uint16_t> halves;
  };
  [[nodiscard]] const Object *earlier(const Object &object) const;
  static void
  writeLook(psx::present::GuestRedraw &redraw, const Object &from, const Object &object, float t);

  const ObjectLayout &layout_;
  std::vector<Object> from_;
  std::vector<Object> to_;
  mutable std::vector<Placed> placed_; // by the replay being drawn
};

} // namespace spider::replay
