#include "spiderman1/runtime.h"

#include "crt0_boot.h"
#include "game.h"
#include "guest_code_module.h"
#include "runtime/stage_autosave.h"
#include "spiderman1/face_writer.h"
#include "spiderman1/frame_driver.h"
#include "spiderman1/guest_layout.h"
#include "spiderman1/load_floor.h"
#include "spiderman1/platform_facts.h"
#include "spiderman1/screen_cull.h"
#include "spiderman1/session.h"
#include "spiderman1/split_grid.h"
#include "spiderman1/view_publish.h"

namespace spider::spider1 {
namespace {

psx::config::Var<bool> cvAutosave("PSXPORT_SPIDER1_AUTOSAVE", true, psx::config::kSaved);
const psx::config::Registration kAutosaveRegistration{cvAutosave};

// RE: spider-man-decomp docs/notes/saving.md (SLUS_008.75).
constexpr StageAutosave::Layout stageAutosave{
    .fileName = "BASLUS-00875SPD",
    .fileBytes = 0xA00u,
    .setting = &cvAutosave,
    .overlays = overlayList,
    .savePrompt = 0x8006F294u,
    .overlayLoad = 0x8001B990u,
    .overlayUnload = 0x8001BDCCu,
    .shellName = 0x800B57E8u,
    .shellHeap = 1u,
    .cardWrite = 0x80014F00u,
    .costume = 0x80046B40u,
    .applyRecord = 0x8006D1C0u,
    .shellChecksum = 0x15394u,
    .shellMerge = 0x1531Cu,
    .frontEndCostumeReturn = 0x18090u,
    .shellAfterCostume = 0u,
    .record = 0x800A5688u,
    .recordBytes = 0xB4u,
    .inProgress = 0x800A5700u,
    .recordCostume = 0x800A5704u,
    .fileBuffer = 0x800967CCu,
    .slotsOffset = 0x200u,
    .slotCount = 8u,
    .tailBytes = 0x242u,
    .gameTail = 0x800A51D0u,
    .tailCopyOffset = 0u,
    .tailCopyBytes = 0x242u,
    .resumeRow = 0u,
    .stringCopyN = 0u,
    .levels = levelWarpLayout,
};

} // namespace

Runtime::Runtime()
    : spider::Runtime(
          psx::hle::StockVSync({.entry = vsyncAddress, .queryCounter = libetcVblankCountAddress}),
          padBuffers,
          guestDmaCallbackTable),
      libgte_(libgteEntries), libcd_(libcdEntries, libcdWorkArea, 0) {}

void Runtime::startProgram(Core &core) {
  psx::game::Crt0Boot{crt0Image}.run(core);
  core.game->frameDriverAs<FrameDriver>().beginGuest(core);
}

void Runtime::registerOverrides(Game &game) {
  spider::Runtime::registerOverrides(game);
  libgte_.bind(game);
  libcd_.bind(game);
  game.frameDriverAs<FrameDriver>().installOverrides();
  session(game.core).stream.install();
  LoadFloor::install(game.core);
  ViewPublish::install(game.core);
  ScreenCull::install(game.core);
  FaceWriter::install(game.core);
  SplitGrid::install(game.core);
  DrawReplay::registerOverrides(game.core);
  StageAutosave::registerOverrides<stageAutosave>(game.core);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(game.core);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game, FrameDriver::executeHostTurn);
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  return &session(core).drawReplay.frame();
}

void Runtime::reportRun(Core &core) const {
  session(core).drawReplay.poses().report();
}

void Runtime::stockCdReadLanded(Core &core, const psx::cd::StockReadLanding &landing) {
  psx::code_module::publishStockReadLanding(core, landing, overlayHeapArena);
}

} // namespace spider::spider1
