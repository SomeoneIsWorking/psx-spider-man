#include "spiderman1/stage_autosave.h"

#include "spiderman1/shell_overlay.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "memcard.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"

#include <config_var.h>
#include <enhancement_gate.h>
#include <lucent/log.h>

#include <algorithm>
#include <optional>
#include <vector>

namespace spider::spider1 {
namespace {

constexpr std::uint32_t kSavePrompt = 0x8006F294u;
constexpr std::uint32_t kOverlayLoad = 0x8001B990u;   // (name, heap)
constexpr std::uint32_t kOverlayUnload = 0x8001BDCCu; // (name)
constexpr std::uint32_t kShellName = 0x800B57E8u;     // "shell", the prompt's own copy
constexpr std::uint32_t kShellHeap = 1u;
constexpr std::uint32_t kCardWrite = 0x80014F00u;   // the file buffer to the card; 0 on success
constexpr std::uint32_t kCostume = 0x80046B40u;     // (table, costume + 1)
constexpr std::uint32_t kApplyRecord = 0x8006D1C0u; // difficulty and pad options from the record

// Shell offsets: the record checksum, the tail merge, and the return of the front end's first
// costume call (shell entry 0), which comes before its Continue choice.
constexpr std::uint32_t kShellChecksum = 0x15394u;
constexpr std::uint32_t kShellMerge = 0x1531Cu;
constexpr std::uint32_t kFrontEndCostumeReturn = 0x18090u;

// The game record: checksum word, level name, progress; +0x78 a game is in progress, +0x7C costume.
constexpr std::uint32_t kRecord = 0x800A5688u;
constexpr std::uint32_t kRecordBytes = 0xB4u;
constexpr std::uint32_t kInProgress = kRecord + 0x78u;
constexpr std::uint32_t kRecordCostume = kRecord + 0x7Cu;
// The card file buffer: a 0x200-byte header, eight record slots, then the tail shared by all
// slots, merged into 0x800A51D0.
constexpr std::uint32_t kFileBuffer = 0x800967CCu;
constexpr std::uint32_t kSlots = kFileBuffer + 0x200u;
constexpr std::uint32_t kSlotCount = 8u;
constexpr std::uint32_t kFileTail = kSlots + kSlotCount * kRecordBytes;
constexpr std::uint32_t kTailBytes = 0x242u;
constexpr std::uint32_t kGameTail = 0x800A51D0u;

psx::config::Var<bool> cvAutosave("PSXPORT_SPIDER1_AUTOSAVE", true, psx::config::kSaved);
const psx::config::Registration kRegistration{cvAutosave};

bool enabled() {
  return psx::config::enh(cvAutosave);
}

void copyGuest(Core &core, std::uint32_t from, std::uint32_t to, std::uint32_t bytes) {
  for (std::uint32_t i = 0; i < bytes; ++i) {
    core.mem_w8(to + i, core.mem_r8(from + i));
  }
}

// The shared tail as both card lists leave it: merged into the file, then the file's copy is the
// game's.
void mergeTail(Core &core, std::uint32_t shell) {
  psx::cpu::callGuestNow(
      core, "stage_autosave::mergeTail", shell + kShellMerge, kFileTail, kGameTail);
  copyGuest(core, kFileTail, kGameTail, kTailBytes);
}

// The prompt's YES without the save list: the record into slot 0 of a fresh file, written by
// Card_write.
void savePrompt(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  c.r[4] = kShellName;
  c.r[5] = kShellHeap;
  psx::cpu::callGuestToReturnResuming(c,
                                      "stage_autosave::loadShell",
                                      kOverlayLoad,
                                      link,
                                      std::nullopt,
                                      psx::cpu::kUnboundedCallTurns);
  const std::uint32_t shell = shellBase(c);
  if (shell == 0u) {
    lucent::warn("spider1-autosave", "the shell did not load: the level is not saved");
    c.r[31] = link;
    return;
  }
  c.mem_w32(
      kRecord,
      psx::cpu::callGuestNowResult(c, "stage_autosave::checksum", shell + kShellChecksum, kRecord));
  for (std::uint32_t offset = 0; offset < kSlotCount * kRecordBytes + kTailBytes; ++offset) {
    c.mem_w8(kSlots + offset, 0);
  }
  copyGuest(c, kRecord, kSlots, kRecordBytes);
  mergeTail(c, shell);
  c.game->cardAutosave.keptWrite(StageAutosave::kFileName, StageAutosave::kFileBytes, [&] {
    return psx::cpu::callOriginalResumingToReturn(
               c, "stage_autosave::cardWrite", kCardWrite, link, psx::cpu::kUnboundedCallTurns) ==
           0u;
  });
  c.r[4] = kShellName;
  psx::cpu::callGuestNow(c, "stage_autosave::unloadShell", kOverlayUnload);
  c.r[31] = link;
}

// A save the player wrote from the save list: the slot holding the record becomes slot 0 of the
// copy.
void cardWrite(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  const std::uint32_t result = psx::cpu::callOriginalResumingToReturn(
      c, "stage_autosave::cardWrite original", kCardWrite, link, psx::cpu::kUnboundedCallTurns);
  c.r[31] = link;
  if (!enabled() || result != 0u) {
    return;
  }
  Memcard &card = c.game->memcard;
  const int block = card.dirFind(StageAutosave::kFileName);
  std::vector<std::uint8_t> file(StageAutosave::kFileBytes);
  if (block < 0 || !card.readFile(block, 0, file)) {
    return;
  }
  std::vector<std::uint8_t> record(kRecordBytes);
  for (std::uint32_t i = 0; i < kRecordBytes; ++i) {
    record[i] = c.mem_r8(kRecord + i);
  }
  const auto slots = file.begin() + (kSlots - kFileBuffer);
  for (std::uint32_t slot = 0; slot < kSlotCount; ++slot) {
    const auto saved = slots + slot * kRecordBytes;
    if (std::equal(record.begin(), record.end(), saved)) {
      std::copy(saved, saved + kRecordBytes, slots);
      std::fill(slots + kRecordBytes, slots + kSlotCount * kRecordBytes, std::uint8_t{0});
      c.game->cardAutosave.keptBytes(StageAutosave::kFileName, file, false);
      return;
    }
  }
}

// The newest copy's slot 0 into the record, as the Load Game list loads a slot. False without a
// valid one.
bool continueNewest(Core &core, std::uint32_t shell) {
  const std::optional<std::vector<std::uint8_t>> newest = core.game->cardAutosave.newestBytes();
  if (!newest || newest->size() < StageAutosave::kFileBytes) {
    return false;
  }
  for (std::uint32_t i = 0; i < StageAutosave::kFileBytes; ++i) {
    core.mem_w8(kFileBuffer + i, (*newest)[i]);
  }
  const std::uint32_t stored = core.mem_r32(kSlots);
  if (stored == 0u ||
      psx::cpu::callGuestNowResult(
          core, "stage_autosave::checksum", shell + kShellChecksum, kSlots) != stored) {
    lucent::warn("spider1-autosave", "the newest copy's record fails its checksum: not continued");
    return false;
  }
  copyGuest(core, kSlots, kRecord, kRecordBytes);
  mergeTail(core, shell);
  psx::cpu::callGuestNow(core, "stage_autosave::applyRecord", kApplyRecord);
  lucent::info("spider1-autosave", "the newest copy is the game record: Continue");
  return true;
}

// The front end's first costume call: the newest save is loaded first, so the menu opens on
// Continue with its costume.
void costume(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  const std::uint32_t shell = shellBase(c);
  if (enabled() && shell != 0u && link == shell + kFrontEndCostumeReturn &&
      c.mem_r8(kInProgress) == 0u && continueNewest(c, shell)) {
    c.r[5] = c.mem_r8(kRecordCostume) + 1u;
  }
  psx::cpu::callOriginalResumingToReturn(
      c, "stage_autosave::costume original", kCostume, link, psx::cpu::kUnboundedCallTurns);
  c.r[31] = link;
}

} // namespace

void StageAutosave::registerOverrides(Core &core) {
  core.game->cardAutosave.setHostOnly(true);
  // The retail prompt is a modal frame loop, so it is replaced only when the setting is on at
  // start.
  if (enabled()) {
    psx::cpu::installNativeOverride(core, kSavePrompt, "stage_autosave::savePrompt", savePrompt);
  }
  psx::cpu::installNativeOverride(core, kCardWrite, "stage_autosave::cardWrite", cardWrite);
  psx::cpu::installNativeOverride(core, kCostume, "stage_autosave::costume", costume);
}

} // namespace spider::spider1
