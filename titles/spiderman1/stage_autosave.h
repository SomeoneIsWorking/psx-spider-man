#pragma once

#include <cstdint>

class Core;

namespace spider::spider1 {

// The stage-boundary save prompt as an autosave, and the title menu's Continue on the newest save.
// RE: spider-man-decomp docs/notes/saving.md.
//
// Retail: main mode 3 calls Save_prompt 0x8006F294 ("SAVE GAME PROGRESS ?"); YES loads the shell
// and runs its save list (entry 1), which stores Record_checksum (shell + 0x15394) in the game
// record's first word, copies the 0xB4-byte record into a slot of the card file buffer, merges the
// shared tail (shell + 0x1531C) and writes the file with Card_write 0x80014F00. The front end
// (shell entry 0) selects Continue when the record says a game is in progress.
//
// Here the prompt is skipped: the same steps run into a fresh file image (slot 0 only) and the
// bytes Card_write left on the card are kept as psxport CardAutosave's newest copy, the card put
// back. A save the player makes from the save list is kept too, its slot moved to slot 0. On
// entering the front end with no game in progress, the newest copy's slot 0 becomes the record the
// way the shell's Load Game list loads a slot, so the menu opens on Continue.
class StageAutosave {
public:
  static void registerOverrides(Core &core);

  static constexpr const char *kFileName = "BASLUS-00875SPD";
  static constexpr std::uint32_t kFileBytes = 0xA00u;
};

} // namespace spider::spider1
