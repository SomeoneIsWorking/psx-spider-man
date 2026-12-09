---
id: 46
title: A level warp from a played Spider-Man 1 level waits in the level-change mode for the level movie or the save prompt
status: fixed
symptom: after `warp l1a2_t` from the demo, a second `warp l1a1_t` or `warp l1a3_t` sat in main mode 3 for 3500+ fields, with load removal on or off
tags: spiderman1,load,warp
created: 2026-12-09
updated: 2026-12-09
---

# 0046 — A warp from a played level waits in mode 3, it does not hang

Not a hang and not a warp defect: the warp enters the level change the way a level exit does, and mode 3 (main
`0x8002C5F8`) then runs the game's own player-facing screens, driven here with `pause` and `step N`:

- `l1a1_t`: the level intro movie (`FUN_80010080` through `Movie_play`, 3213 retail STR fields, about 53 s). Left alone it
  ends and mode 0 returns (11409 fields after the warp in `scratch/stall/d_on`). Start ends it through
  `ScreenSkip::movieField` (mode 0 after 414 fields, `scratch/stall/e_on1`).
- `l1a3_t`: `FUN_8006F294`, "SAVE GAME PROGRESS ?" (NO / YES, X selects), spinning until a pad press. YES opens the
  Save Game list, NO returns to mode 0 with the player in the level (`scratch/stall/g_on`, `j_on`, `k_on`). The
  first warp (demo to `l1a2_t`) shows neither, so it returned in 11 fields.

The mode-3 trace is the same with `PSXPORT_SPIDER1_LOAD_REMOVAL` on or off. The save prompt is the stage-boundary
save prompt that the workspace rules replace with an autosave; that is goal G006 (S022, 2026-12-09: the prompt no
longer waits), not this defect.

Proof: demo to `l1a2_t`, to `l1a1_t` (Start on the movie), to `l1a3_t` (Up, X on the prompt) reaches mode 0 with the
player in each new level; four runs, load removal on twice and off twice (`scratch/stall/proof_load.txt`).
