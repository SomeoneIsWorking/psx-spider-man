---
id: 55
title: Aimed web zip to a chosen surface
status: planned
created: 2026-12-22
---

# 0055 — Aimed web zip to a chosen surface

Asked for 2026-12-22: an aiming mode in which the player targets a surface, then presses R1 to zip to it.

## Design
- While aiming, a marker shows the surface the zip would land on, and shows when there is none in reach.
- R1 while aiming zips to the marked surface, with the same stop and animation as the game's zip (issue 0054), and
  Spider-Man ends clinging to that surface, wall or ceiling.
- Outside the aiming mode R1 keeps issue 0054's tap and hold.
- Open: which control enters the mode, and whether the game's own web aiming can carry it. Read the game's aiming code
  first.
- Part of the web zip mod in both titles, through the shared `spider::WebZip`.
