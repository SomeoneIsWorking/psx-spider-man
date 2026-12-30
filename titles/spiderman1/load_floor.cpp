#include "spiderman1/load_floor.h"

#include "core.h"
#include "execution_control.h"
#include "native_dispatch.h"

#include <array>

namespace spider::spider1 {
namespace {

psx::config::Var<bool> cvLoadRemoval("PSXPORT_SPIDER1_LOAD_REMOVAL", true, psx::config::kRunOnly);
const psx::config::Registration kRegistration{cvLoadRemoval};

constexpr std::array<LoadCover::Range, 3> kCoverSpins{
    {{0x8002C3C0u, 0x8002C3CCu}, {0x8002C4B8u, 0x8002C4C4u}, {0x8002C694u, 0x8002C6A0u}}};

bool waitsByPolling(std::uint32_t caller) {
  return caller == bootLoadFloorReturn || caller == chapterCoverReturn ||
         caller == marketingStillReturn;
}

} // namespace

const LoadCover loadCover({.hold = 0x800B5464u,
                           .capture = {0x800604CCu, 0x80060740u},
                           .spins = kCoverSpins,
                           .setting = &cvLoadRemoval});

void LoadFloor::install(Core &core) {
  psx::cpu::installNativeOverride(core, padRead, "Spider Pad_read", readPad);
}

bool LoadFloor::polled(const Core &core, std::uint32_t guestPc) {
  return guestPc == padRead && core.pc == padRead && waitsByPolling(core.r[31]);
}

bool LoadFloor::hidden(const Core &core) {
  return core.r[31] == bootLoadFloorReturn && loadCover.enabled();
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
