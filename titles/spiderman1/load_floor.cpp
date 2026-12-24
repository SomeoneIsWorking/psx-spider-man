#include "spiderman1/load_floor.h"

#include "spiderman1/load_cover.h"

#include "core.h"
#include "execution_control.h"
#include "native_dispatch.h"

namespace spider::spider1 {
namespace {

bool waitsByPolling(std::uint32_t caller) {
  return caller == bootLoadFloorReturn || caller == chapterCoverReturn ||
         caller == marketingStillReturn;
}

} // namespace

void LoadFloor::install(Core &core) {
  psx::cpu::installNativeOverride(core, padRead, "Spider Pad_read", readPad);
}

bool LoadFloor::polled(const Core &core, std::uint32_t guestPc) {
  return guestPc == padRead && core.pc == padRead && waitsByPolling(core.r[31]);
}

bool LoadFloor::hidden(const Core &core) {
  return core.r[31] == bootLoadFloorReturn && LoadCover::enabled();
}

void LoadFloor::readPad(Core *core) {
  const std::uint32_t caller = core->r[31];
  if (!psx::cpu::callOriginalOrPropagate(*core, padRead) || !waitsByPolling(caller)) {
    return;
  }
  psx::cpu::requestExecutionExit(*core,
                                 {psx::cpu::ExecutionExitReason::CooperativeYield,
                                  padRead,
                                  0,
                                  "Spider-Man 1 pad poll loop passes one field"});
}

} // namespace spider::spider1
