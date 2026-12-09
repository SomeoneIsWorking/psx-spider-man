#include "spiderman1/load_cover.h"

#include "core.h"

#include <config_var.h>
#include <enhancement_gate.h>

namespace spider::spider1 {
namespace {

psx::config::Var<bool> cvLoadRemoval("PSXPORT_SPIDER1_LOAD_REMOVAL", true, psx::config::kRunOnly);
const psx::config::Registration kRegistration{cvLoadRemoval};

} // namespace

bool LoadCover::enabled() {
  return psx::config::enh(cvLoadRemoval);
}

bool LoadCover::spinning(Core &core) {
  if (!enabled()) {
    return false;
  }
  for (std::size_t loop = 0; loop < std::size(coverSpinBegin); ++loop) {
    if (core.pc >= coverSpinBegin[loop] && core.pc <= coverSpinLast[loop]) {
      return core.mem_r32(coverHold) != 0u;
    }
  }
  return false;
}

bool LoadCover::inCapture(std::uint32_t guestPc) {
  return enabled() && guestPc >= coverCaptureBegin && guestPc < coverCaptureEnd;
}

} // namespace spider::spider1
