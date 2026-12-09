---
id: 47
title: "Enter Electro keeps its stage-boundary save prompt and has no Continue on the newest save"
status: fixed
symptom: Spider-Man 2 carries the same "save game progress ?" prompt and BASLUS-01378 card file as Spider-Man 1, and neither autosaves nor leads its menu with a selected Continue
tags: spiderman2,save
created: 2026-12-09
updated: 2026-12-09
---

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

> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
>
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]
> [quote removed]

# 0047 — Enter Electro keeps its stage-boundary save prompt

`SLUS_013.78` has the strings Spider-Man 1's prompt and card screens use (`save game progress ?` at file 0x8EB14,
`Continue not`, `save completed`, `bu00:BASLUS-01378` at 0x931CC), so it stops between stages the same way. G006
asks for the same autosave and Continue as Spider-Man 1 (`spider1::StageAutosave`).

Blocked: Enter Electro presents nothing past the Marvel logo (issue 0039) and has no warp (issue 0040), so the prompt
cannot be reached to trace its save path; nothing is planned from Spider-Man 1's addresses (AGENTS.md: no address or
behaviour inferred from lineage).

WIP for the open items above is on branch `wip/sm2-autosave` in psx-spider-man (11e02e6: shared `game/runtime/stage_autosave.*`, Enter Electro wired) and psxport (4d6c3366); evidence in `scratch/sm2save/`. Land it from there: Spider-Man 1 route recheck, two identical runs, then split the wip commits.
