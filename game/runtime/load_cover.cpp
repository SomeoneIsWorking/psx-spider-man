#include "runtime/load_cover.h"

#include "core.h"

#include <algorithm>
#include <enhancement_gate.h>

namespace spider {
namespace {

bool holds(const LoadCover::Range &range, std::uint32_t pc) {
  return pc >= range.first && pc <= range.last;
}

} // namespace

bool LoadCover::enabled() const {
  return psx::config::enh(*layout_.setting);
}

bool LoadCover::spinning(Core &core) const {
  return enabled() &&
         std::ranges::any_of(layout_.spins,
                             [&](const Range &spin) {
                               return holds(spin, core.pc);
                             }) &&
         core.mem_r32(layout_.hold) != 0u;
}

bool LoadCover::inCapture(std::uint32_t guestPc) const {
  return enabled() && holds(layout_.capture, guestPc);
}

} // namespace spider
