#include "spiderman2/runtime.h"

#include "game.h"
#include "runtime/stage_autosave.h"
#include "spiderman2/frame_driver.h"
#include "spiderman2/guest_facts.h"
#include "spiderman2/overlay_loader.h"

#include <lucent/log.h>

namespace spider::enterelectro {
namespace {

psx::config::Var<bool> cvAutosave("PSXPORT_SPIDER2_AUTOSAVE", true, psx::config::kSaved);
const psx::config::Registration kAutosaveRegistration{cvAutosave};

// RE: spider-man-decomp docs/notes/saving.md (SLUS_013.78). Save_prompt's YES names the level with
// the lowest completion count, runs shell entry 1 (the save list) and puts the name back.
constexpr StageAutosave::Layout stageAutosave{
    .fileName = "BASLUS-01378",
    .fileBytes = 0x980u,
    .setting = &cvAutosave,
    .overlays = overlayList,
    .savePrompt = 0x8007A3C4u,
    .overlayLoad = 0x8001E8E4u,
    .overlayUnload = 0x8001ED48u,
    .shellName = 0x800C2954u,
    .shellHeap = 1u,
    .cardWrite = 0x80016B28u,
    .costume = 0x8004E4B0u,
    .applyRecord = 0x8007873Cu,
    .shellChecksum = 0xE878u,
    .shellMerge = 0xE7C8u,
    .frontEndCostumeReturn = 0x11F80u,
    .shellAfterCostume = 0xC124u,
    .record = 0x800B3180u,
    .recordBytes = 0xB4u,
    .inProgress = 0x800B31EEu,
    .recordCostume = 0x800B31F2u,
    .fileBuffer = 0x800A29E0u,
    .slotsOffset = 0x200u,
    .slotCount = 8u,
    .tailBytes = 0x1E0u,
    .gameTail = 0x800B2DA4u,
    .tailCopyOffset = 3u,
    .tailCopyBytes = 0x15Eu,
    .resumeRow = 0x8007A6CCu,
    .stringCopyN = 0x80069E28u,
    .levels = levelWarpLayout,
};

} // namespace

Runtime::Runtime()
    : spider::Runtime(
          psx::hle::StockVSync({.entry = vsyncAddress, .queryCounter = libetcVblankCountAddress}),
          padBuffers,
          guestDmaCallbackTable) {}

void Runtime::registerOverrides(Game &game) {
  spider::Runtime::registerOverrides(game);
  OverlayLoader::install(game.core);
  StageAutosave::registerOverrides<stageAutosave>(game.core);
  game.frameDriverAs<FrameDriver>().installOverrides();
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game);
}

void Runtime::reportRun(Core &core) const {
  const FrameDriver &driver = core.game->frameDriverAs<FrameDriver>();
  lucent::info("frame",
               "Spider-Man 2 run: {} presented turn(s), {} waited turn(s), {} field(s)",
               driver.presentedFrames(),
               driver.waitedFields(),
               driver.fields());
}

} // namespace spider::enterelectro
