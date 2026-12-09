---
id: 46
title: A level warp from a played Spider-Man 1 level stays in the level-change mode, with load removal on or off
status: open
symptom: after `warp l1a2_t` from the demo, a second `warp l1a1_t` or `warp l1a3_t` sets main mode 3 and never returns to mode 0 (3500+ fields, same with PSXPORT_SPIDER1_LOAD_REMOVAL=0)
tags: spiderman1,load,warp
created: 2026-12-09
updated: 2026-12-09
---

# 0046 — A warp from a played level never leaves mode 3

Found measuring loading removal (project goal G005, state S020). `scratch/load/l2l_{on,off}` and
`l2l3_{on,off}` log `[load]` lines: the first warp (demo to `l1a2_t`) reaches mode 0 in both settings; the second
raises mode 3 and no mode-0 line follows. The cause is not traced: either `LevelWarp` leaves a word the retail
level-change exit sets (the warp writes only the level name and mode), or the mode-3 handler (main
`0x8002C354`, `FUN_800604CC` then the level load) waits on something a played level holds. The level script's own
change-level exit is not exercised by the warp, so level to level through play is unproven.

Also open under G005 (S020): death and restart (no debug route reaches it), the shell's own level cover movies,
and the three fields (not classified) at `0x800624B8` inside `FUN_8006be28` (`FUN_80062410`).
