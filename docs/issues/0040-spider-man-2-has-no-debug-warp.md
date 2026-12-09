---
id: 40
title: "Spider-Man 2 has no debug warp"
status: fixed
created: 2026-11-03
updated: 2026-12-09
---

# 0040 — Spider-Man 2 has no debug warp

Status: fixed (2026-12-09). Owner: `game/runtime/level_warp.*` (`spider::LevelWarp`) over
`titles/spiderman2/guest_facts.h` `levelWarpLayout`; menu `game/runtime/debug_menu.*`.

## Observed
In Spider-Man 2, `warp ?` answered `not a debug verb` and the Debug tab said the title declares no debug routes.

## Route the game offers (RE, `external/spider-man-decomp/docs/re-frontier.md` EE-05)
Enter Electro carries its own level table and change-level command, found in `SLUS_013.78` itself:
`Level_table` 0x800A3638, 24 rows of 20 bytes (`e1m0_t`..`e6m4_t`), and the level script's command 0xB5 in
`Script_run` FUN_80066D84, which copies the name (at most 9 characters) to `Level_name` 0x800B3184 and sets
`Main_mode` 0x800C1F90 to 3. `Game_loop` FUN_80031D40 leaves when that word is non-zero; `main`'s case 3 then plays
the level's own movie, portfolio, "SAVE GAME PROGRESS ?" and headline screens and loads the level.

## Fix
Spider-Man 1's warp became the shared `spider::LevelWarp` over a per-title `Layout` (table, name buffer, mode word,
selector, demo flag), with one `spider::DebugMenu` for both titles. Enter Electro's frame driver applies it when a
turn stopped in the gameplay loop's frame wait (the leaf `Field_spin` FUN_80069154 returning to 0x80031E94), after
that frame's update and draw, the same state the 0xB5 command leaves.

## Proof
`scratch/sm2warp/` (psx-spider-man main checkout): `route.sh` (hidden, unpaced, sink 3840x2160, ires 0, fps60 1):
front end (Marvel logo, title, main menu, New Game), New Game on Normal into `e1m0_t`, `warp e2m1_t` (its movie,
portfolio, the save prompt answered NO, the Daily Bugle headline) and `warp e3m1_t` (no prompt) each reach the
gameplay loop with Spider-Man in the level. Two runs, `r1` and `r2`, give the same pictures (`identity.txt`).
Spider-Man 1's `warp l1a2_t` from its attract demo still arrives (`sm1/`).
