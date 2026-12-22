#include "runtime/stage_autosave.h"

#include "runtime/save_wording.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "memcard.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"

#include <enhancement_gate.h>
#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

namespace spider {
namespace {

bool enabled(const StageAutosave::Layout &layout) {
  return psx::config::enh(*layout.setting);
}

std::uint32_t slots(const StageAutosave::Layout &layout) {
  return layout.fileBuffer + layout.slotsOffset;
}

std::uint32_t fileTail(const StageAutosave::Layout &layout) {
  return slots(layout) + layout.slotCount * layout.recordBytes;
}

void copyGuest(Core &core, std::uint32_t from, std::uint32_t to, std::uint32_t bytes) {
  for (std::uint32_t i = 0; i < bytes; ++i) {
    core.mem_w8(to + i, core.mem_r8(from + i));
  }
}

// The shared tail as both card lists leave it: merged into the file, then the file's copy is the
// game's.
void mergeTail(Core &core, const StageAutosave::Layout &layout, std::uint32_t shell) {
  psx::cpu::callGuestNow(core,
                         "stage_autosave::mergeTail",
                         shell + layout.shellMerge,
                         fileTail(layout),
                         layout.gameTail);
  copyGuest(core,
            fileTail(layout) + layout.tailCopyOffset,
            layout.gameTail + layout.tailCopyOffset,
            layout.tailCopyBytes);
}

std::uint32_t checksum(Core &core,
                       const StageAutosave::Layout &layout,
                       std::uint32_t shell,
                       std::uint32_t record) {
  return psx::cpu::callGuestNowResult(
      core, "stage_autosave::checksum", shell + layout.shellChecksum, record);
}

// The newest copy's slot 0 into the record, as the Load Game list loads a slot. False without a
// valid one.
bool continueNewest(Core &core, const StageAutosave::Layout &layout, std::uint32_t shell) {
  const std::optional<std::vector<std::uint8_t>> newest = core.game->cardAutosave.newestBytes();
  if (!newest || newest->size() < layout.fileBytes) {
    return false;
  }
  for (std::uint32_t i = 0; i < layout.fileBytes; ++i) {
    core.mem_w8(layout.fileBuffer + i, (*newest)[i]);
  }
  const std::uint32_t stored = core.mem_r32(slots(layout));
  if (stored == 0u || checksum(core, layout, shell, slots(layout)) != stored) {
    lucent::warn("stage-autosave", "the newest copy's record fails its checksum: not continued");
    return false;
  }
  copyGuest(core, slots(layout), layout.record, layout.recordBytes);
  mergeTail(core, layout, shell);
  psx::cpu::callGuestNow(core, "stage_autosave::applyRecord", layout.applyRecord);
  lucent::info("stage-autosave", "the newest copy is the game record: Continue");
  return true;
}

} // namespace

void StageAutosave::install(
    Core &core, const Layout &layout, Handler savePrompt, Handler cardWrite, Handler costume) {
  core.game->cardAutosave.setHostOnly(true);
  // The retail prompt is a modal frame loop, so it is replaced only when the setting is on at
  // start.
  if (enabled(layout)) {
    psx::cpu::installNativeOverride(
        core, layout.savePrompt, "stage_autosave::savePrompt", savePrompt);
  }
  psx::cpu::installNativeOverride(core, layout.cardWrite, "stage_autosave::cardWrite", cardWrite);
  psx::cpu::installNativeOverride(core, layout.costume, "stage_autosave::costume", costume);
}

// The prompt's YES without the save list: the record into slot 0 of a fresh file, written by the
// card write.
void StageAutosave::savePrompt(Core &core, const Layout &layout) {
  const std::uint32_t link = core.r[31];
  // The prompt's own String_copyN(from, to, capacity) both ways: the current name aside, the
  // resumed level's in.
  std::vector<std::uint8_t> currentLevel;
  if (layout.resumeRow != 0u) {
    for (std::uint32_t i = 0; i <= layout.levels.nameCapacity; ++i) {
      currentLevel.push_back(core.mem_r8(layout.levels.levelName + i));
      if (currentLevel.back() == 0u) {
        break;
      }
    }
    const std::uint32_t row =
        psx::cpu::callGuestNowResult(core, "stage_autosave::resumeRow", layout.resumeRow);
    psx::cpu::callGuestNow(
        core,
        "stage_autosave::resumeLevel",
        layout.stringCopyN,
        core.mem_r32(layout.levels.levelTable + row * layout.levels.rowBytes + LevelWarp::rowName),
        layout.levels.levelName,
        layout.levels.nameCapacity);
  }
  core.r[4] = layout.shellName;
  core.r[5] = layout.shellHeap;
  // Run as an original body, so the guest's CD interrupt handler reaches the load as on hardware.
  psx::cpu::callOriginalResumingToReturn(
      core, "stage_autosave::loadShell", layout.overlayLoad, link, psx::cpu::kUnboundedCallTurns);
  const std::uint32_t shell = shellBase(core, layout.overlays);
  if (shell == 0u) {
    lucent::warn("stage-autosave", "the shell did not load: the level is not saved");
  } else {
    core.mem_w32(layout.record, checksum(core, layout, shell, layout.record));
    for (std::uint32_t offset = 0;
         offset < layout.slotCount * layout.recordBytes + layout.tailBytes;
         ++offset) {
      core.mem_w8(slots(layout) + offset, 0);
    }
    copyGuest(core, layout.record, slots(layout), layout.recordBytes);
    mergeTail(core, layout, shell);
    core.game->cardAutosave.keptWrite(layout.fileName, layout.fileBytes, [&] {
      return psx::cpu::callOriginalResumingToReturn(core,
                                                    "stage_autosave::cardWrite",
                                                    layout.cardWrite,
                                                    link,
                                                    psx::cpu::kUnboundedCallTurns) == 0u;
    });
    psx::cpu::callGuestNow(
        core, "stage_autosave::unloadShell", layout.overlayUnload, layout.shellName);
  }
  if (layout.resumeRow != 0u) {
    for (std::uint32_t i = 0; i < currentLevel.size(); ++i) {
      core.mem_w8(layout.levels.levelName + i, currentLevel[i]);
    }
  }
  core.r[31] = link;
}

// A save the player wrote from the save list: the slot holding the record becomes slot 0 of the
// copy.
void StageAutosave::cardWrite(Core &core, const Layout &layout) {
  const std::uint32_t link = core.r[31];
  const std::uint32_t result =
      psx::cpu::callOriginalResumingToReturn(core,
                                             "stage_autosave::cardWrite original",
                                             layout.cardWrite,
                                             link,
                                             psx::cpu::kUnboundedCallTurns);
  core.r[31] = link;
  if (!enabled(layout) || result != 0u) {
    return;
  }
  Memcard &card = core.game->memcard;
  const int block = card.dirFind(layout.fileName);
  std::vector<std::uint8_t> file(layout.fileBytes);
  if (block < 0 || !card.readFile(block, 0, file)) {
    return;
  }
  std::vector<std::uint8_t> record(layout.recordBytes);
  for (std::uint32_t i = 0; i < layout.recordBytes; ++i) {
    record[i] = core.mem_r8(layout.record + i);
  }
  const auto first = file.begin() + layout.slotsOffset;
  for (std::uint32_t slot = 0; slot < layout.slotCount; ++slot) {
    const auto saved = first + slot * layout.recordBytes;
    if (std::equal(record.begin(), record.end(), saved)) {
      std::copy(saved, saved + layout.recordBytes, first);
      std::fill(first + layout.recordBytes,
                first + layout.slotCount * layout.recordBytes,
                std::uint8_t{0});
      core.game->cardAutosave.keptBytes(layout.fileName, file, false);
      return;
    }
  }
}

// The front end's first costume call: the newest save is loaded first, so the menu opens on
// Continue with its costume.
void StageAutosave::costume(Core &core, const Layout &layout) {
  const std::uint32_t link = core.r[31];
  // The load's guest calls take a0..a3; Costume_set still needs the front end's table in a0.
  const std::array<std::uint32_t, 4> arguments{core.r[4], core.r[5], core.r[6], core.r[7]};
  const std::uint32_t shell = shellBase(core, layout.overlays);
  const bool frontEnd = shell != 0u && link == shell + layout.frontEndCostumeReturn;
  if (frontEnd) {
    rewordMenuItem(core, shell + layout.shellCardItem);
  }
  const bool continued = enabled(layout) && frontEnd && core.mem_r8(layout.inProgress) == 0u &&
                         continueNewest(core, layout, shell);
  std::copy(arguments.begin(), arguments.end(), &core.r[4]);
  if (continued) {
    core.r[5] = core.mem_r8(layout.recordCostume) + 1u;
  }
  psx::cpu::callOriginalResumingToReturn(core,
                                         "stage_autosave::costume original",
                                         layout.costume,
                                         link,
                                         psx::cpu::kUnboundedCallTurns);
  if (continued && layout.shellAfterCostume != 0u) {
    psx::cpu::callGuestNow(core, "stage_autosave::afterCostume", shell + layout.shellAfterCostume);
  }
  core.r[31] = link;
}

} // namespace spider
