#include "replay/clock_motion.h"

#include "blend.h"
#include "core.h"
#include "guest_redraw.h"

namespace spider::replay {

void ClockMotion::sample(Core &core) {
  from_ = to_;
  to_ = core.mem_r32(layout_.fields);
}

psx::present::MotionCount ClockMotion::write(psx::present::GuestRedraw &redraw, float t) const {
  // A level start sets the clock back.
  if (to_ < from_) {
    return {.drawn = 1u, .unpaired = 1u};
  }
  const std::uint32_t between = psx::present::lerpWord(from_, to_, t);
  redraw.writeWord(layout_.fields, between);
  // The colour cycle steps by the time since the last draw, which was the later tick's: none.
  redraw.writeWord(layout_.lastDrawn, between);
  return {.drawn = 1u};
}

} // namespace spider::replay
