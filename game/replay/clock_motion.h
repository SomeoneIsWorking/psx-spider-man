// clock_motion.h — the field clock the draw animates surfaces from: Model_scrollTextures derives
// every scrolling face's texture coordinates from it, so an in-between drawn at the time between
// two ticks shows them halfway.
#pragma once

#include "replay/layout.h"

#include "motion_set.h"

#include <cstdint>

class Core;

namespace spider::replay {

class ClockMotion final : public psx::present::MotionSource {
public:
  explicit ClockMotion(const ClockLayout &layout) : layout_(layout) {}

  [[nodiscard]] const char *name() const override {
    return "clock";
  }
  void sample(Core &core) override;
  psx::present::MotionCount write(psx::present::GuestRedraw &redraw, float t) const override;

private:
  const ClockLayout &layout_;
  std::uint32_t from_ = 0;
  std::uint32_t to_ = 0;
};

} // namespace spider::replay
