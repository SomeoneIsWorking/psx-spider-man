#pragma once

#include "runtime/level_warp.h"
#include "runtime/shell_overlay.h"

#include <config_var.h>

#include <cstdint>

class Core;

namespace spider {

// The stage-boundary save prompt as an autosave, and the title menu's Continue on the newest save,
// for both titles. RE: spider-man-decomp docs/notes/saving.md.
//
// Retail: main's level change calls the save prompt ("SAVE GAME PROGRESS ?"); YES loads the shell
// and runs its save list, which stores the record checksum in the game record's first word, copies
// the record into a slot of the card file buffer, merges the shared tail and writes the file with
// the card write. The front end selects Continue when the record says a game is in progress.
//
// Here the prompt is skipped: the same steps run into a fresh file image (slot 0 only) and the
// bytes the card write left on the card are kept as psxport CardAutosave's newest copy, the card
// put back. A save the player makes from the save list is kept too, its slot moved to slot 0. On
// entering the front end with no game in progress, the newest copy's slot 0 becomes the record the
// way the shell's Load Game list loads a slot, so the menu opens on Continue.
class StageAutosave {
public:
  struct Layout {
    // The card file's directory name and the bytes the card write stores.
    const char *fileName;
    std::uint32_t fileBytes;
    const psx::config::Var<bool> *setting;
    OverlayList overlays;

    // Resident code: the prompt, Overlay_load(name, heap), Overlay_unload(name), the prompt's own
    // "shell" string, the card write (0 on success), Costume_set(table, costume + 1) and the record
    // apply the Load Game list runs before it.
    std::uint32_t savePrompt;
    std::uint32_t overlayLoad;
    std::uint32_t overlayUnload;
    std::uint32_t shellName;
    std::uint32_t shellHeap;
    std::uint32_t cardWrite;
    std::uint32_t costume;
    std::uint32_t applyRecord;

    // Shell offsets: the record checksum (record), the tail merge (file tail, game tail), the
    // return of the front end's first Costume_set, and what the Load Game list runs after its
    // Costume_set (0: nothing).
    std::uint32_t shellChecksum;
    std::uint32_t shellMerge;
    std::uint32_t frontEndCostumeReturn;
    std::uint32_t shellAfterCostume;
    // The main menu's "memory", the first line of its memory card item.
    std::uint32_t shellCardItem;

    // The game record: checksum word first; a game in progress and the costume are bytes in it.
    std::uint32_t record;
    std::uint32_t recordBytes;
    std::uint32_t inProgress;
    std::uint32_t recordCostume;

    // The card file buffer: header, slots of one record each, then the tail every slot shares.
    // After the merge the lists copy tailCopyBytes from tailCopyOffset of the file's tail over the
    // game's.
    std::uint32_t fileBuffer;
    std::uint32_t slotsOffset;
    std::uint32_t slotCount;
    std::uint32_t tailBytes;
    std::uint32_t gameTail;
    std::uint32_t tailCopyOffset;
    std::uint32_t tailCopyBytes;

    // The prompt saves the record naming the level a resumeRow() call picks from the level table,
    // copied in and back out with String_copyN(from, to, capacity) (0: the record keeps the
    // current level).
    std::uint32_t resumeRow;
    std::uint32_t stringCopyN;
    LevelWarp::Layout levels;
  };

  template <const Layout &layout> static void registerOverrides(Core &core) {
    install(core, layout, &savePrompt<layout>, &cardWrite<layout>, &costume<layout>);
  }

private:
  using Handler = void (*)(Core *);
  static void
  install(Core &core, const Layout &layout, Handler savePrompt, Handler cardWrite, Handler costume);
  static void savePrompt(Core &core, const Layout &layout);
  static void cardWrite(Core &core, const Layout &layout);
  static void costume(Core &core, const Layout &layout);

  template <const Layout &layout> static void savePrompt(Core *core) {
    savePrompt(*core, layout);
  }
  template <const Layout &layout> static void cardWrite(Core *core) {
    cardWrite(*core, layout);
  }
  template <const Layout &layout> static void costume(Core *core) {
    costume(*core, layout);
  }
};

} // namespace spider
