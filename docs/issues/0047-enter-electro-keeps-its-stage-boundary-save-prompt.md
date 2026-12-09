---
id: 47
title: "Enter Electro keeps its stage-boundary save prompt and has no Continue on the newest save"
status: fixed
symptom: Spider-Man 2 carries the same "save game progress ?" prompt and BASLUS-01378 card file as Spider-Man 1, and neither autosaves nor leads its menu with a selected Continue
tags: spiderman2,save
created: 2026-12-09
updated: 2026-12-09
---

> **2026-12-09 (sm2fig, fixed):** after Continue, Spider-Man drew flat red with green specks from the main menu
> on (the menu figure, the demo, `e1m0_t`'s Beast scene); a boot without a save drew him textured. Draw data: every
> costume texture rect `Costume_set` 0x8004E4B0 lists (0x800A63B4) and each CLUT row held the same ten words after
> the Continue boot, all matching the no-save boot after the fix (`scratch/sm2fig/` `texlist.py bs bn`, `fs1 bn`).
> Cause: `StageAutosave::costume` ran the record load's guest calls (checksum, tail merge, `Record_apply`) before the
> original `Costume_set`, and those calls take a0..a3, so the front end's costume table in a0 was lost and the costume
> was unpacked from whatever a0 held. The incoming a0..a3 are now put back before the original runs. Shown: New Game
> and Continue reach the same `e1m0_t` flyby and Beast scene with Spider-Man textured; two Continue runs identical (40 shots, RAM, VRAM), every costume rect and CLUT
> equal to a no-save boot's (`scratch/sm2fig/identity.txt`, `beast_before_cont_new.png`).

> **2026-12-09 (sm2save2, fixed):** landed on the shared `spider::StageAutosave` (`game/runtime/stage_autosave.*`;
> Enter Electro's layout in `titles/spiderman2/runtime.cpp`). Shown in two identical runs each (`scratch/sm2save2/identity.txt`):
> New Game, `e1m0_t`, warp `e2m1_t` saves with the "Saving" icon and no prompt, warp `e3m0_t` saves again and rotates
> the first into backup 1, the card left with no file; a fresh boot's menu opens on CONTINUE and X runs `e1m0_t`'s
> movies into play (`continue2_sheet.png`, `c5/m3.png`). Spider-Man 1 on the moved code: the same copy as before
> (`02c27689`) and Continue into `l1a3_t`; its MEMORY CARD page's SAVE GAME DATA becomes the newest copy with the
> autosave as backup 1 (`manual_sheet.png`). RE: spider-man-decomp `docs/notes/saving.md` (Enter Electro section), EE-06.

> **2026-12-09 (sm2warp):** unblocked. The front end runs (issue 0039 note) and `warp <level>` exists (issue 0040).
> `warp e2m1_t` from `e1m0_t` reaches the prompt: `main` case 3 calls FUN_8007A3C4 when gp+0x838 is zero or the
> row's flag word has bit 1; its menu (record at 0x800C1890, selection byte +0xE, 1 = YES preselected) waits in
> `Field_spin` returning to 0x8007A570; YES swaps the last completed row's name into 0x800B3184 and runs the shell
> overlay's entry 1 (the Save Game list), NO returns and the level loads (`scratch/sm2warp/w2`, `w5`). `warp e3m1_t`
> from `e2m1_t` shows no prompt. Not traced further here.

> **2026-12-09 (sm2save, stopped at session end, not landed):** traced and built, shown working for Enter Electro
> on branch `lane/sm2save` (local commits in `.lanes/sm2save/psx-spider-man` and `.lanes/sm2save/psxport`, not pushed).
> RE: gp = 0x800C1764. Prompt FUN_8007A3C4 (the prompt shows when gp+0x838, the difficulty 0x800C1F9C, is zero or
> the *destination* row has flag 2: e2m1, e3m0, e4m1, e5m1, e5m5, e6m1, e6m4; that is why `e3m1_t` showed none).
> YES copies the level-table name of FUN_8007A6CC's row (lowest completion count) over 0x800B3184, loads "shell"
> (0x800C2954) with FUN_8001E8E4, runs entry 1 through Overlay_call FUN_8001EE40(name, entry, &1, &done), unloads
> with FUN_8001ED48, puts the name back, and asks again while done is 0. Shell (descriptor list [gp+0x610], next
> +0x3C, hash 0xBA6D4D02; base 0x80150300 this load; psxport manifest `spiderman2_shell`): entry 1 save list
> 0x8015F8C0, entry 0 front end 0x80162200, load list 0x8015EF6C, checksum shell+0xE878 (record), tail merge
> shell+0xE7C8 (file tail, game tail) then 0x15E bytes from tail+3 copied over the game's, after-load cheats
> shell+0xC124. Record = 0x800B3180 (0xB4 B; +4 level, +0x3F save name, +0x56 completion counts, +0x6E in
> progress, +0x72 costume); front end menu opens on item 2 CONTINUE when +0x6E is set. Card file `BASLUS-01378`,
> 0x980 B from 0x800A29E0 (0x200 header, 8 slots of 0xB4 at 0x800A2BE0, tail 0x1E0 at 0x800A3180, game tail
> 0x800B2DA4); Card_write 0x80016B28 (0 on success), Card_read 0x80016CA8, header FUN_800169FC; load list applies
> FUN_8007873C then Costume_set 0x8004E4B0(0x800C2908 table, costume + 1); the front end's first Costume_set
> returns to shell+0x11F80.
>
> Code: Spider-Man 1's `StageAutosave` and `shellBase` moved to `game/runtime/` with a per-title `Layout` (each
> title's layout and `PSXPORT_SPIDER{1,2}_AUTOSAVE` in its `runtime.cpp`). Found: a guest call from a native override
> gets no interrupts (`Core::inNativeHostCode`), so Enter Electro's libcd Overlay_load spun forever in CdControl's
> sync wait; run through `callOriginalResumingToReturn` (OriginalBodyScope) it loads. Shown (scratch/sm2save/):
> from `e1m0_t`, `warp e2m1_t` saves with no prompt and the "Saving" icon (`a1/icon1_s.png`), `warp e3m0_t` saves
> again and rotates the first into `card.autosave.1.sav` (`cardA/`), the card image untouched; a fresh boot's menu
> opens on CONTINUE (log "the newest copy is the game record") and X starts e1m0_t's intro (`c2/sheet.png`).
> Open before landing: two identical runs; Spider-Man 1's autosave route rerun on the moved code; Spider-Man 1's
> manual-save-becomes-newest check (not run); docs (codemap, saving notes and SLUS_013.78 symbols in
> spider-man-decomp). The saved record names the lowest-completion level (retail's choice: `e1m0_t` after warps).

# 0047 — Enter Electro keeps its stage-boundary save prompt

`SLUS_013.78` has the strings Spider-Man 1's prompt and card screens use (`save game progress ?` at file 0x8EB14,
`Continue not`, `save completed`, `bu00:BASLUS-01378` at 0x931CC), so it stops between stages the same way. G006
asks for the same autosave and Continue as Spider-Man 1 (`spider1::StageAutosave`).

Blocked: Enter Electro presents nothing past the Marvel logo (issue 0039) and has no warp (issue 0040), so the prompt
cannot be reached to trace its save path; nothing is planned from Spider-Man 1's addresses (AGENTS.md: no address or
behaviour inferred from lineage).

WIP for the open items above is on branch `wip/sm2-autosave` in psx-spider-man (11e02e6: shared `game/runtime/stage_autosave.*`, Enter Electro wired) and psxport (4d6c3366); evidence in `scratch/sm2save/`. Land it from there: Spider-Man 1 route recheck, two identical runs, then split the wip commits.
