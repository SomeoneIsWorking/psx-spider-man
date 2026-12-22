---
id: 54
title: The wall web zip clashes with the game's own R1 zip and lacks its stop and animation
status: resolved
symptom: on a wall, R1 does the mod's zip up the wall where the game's zip up to the ceiling is expected; the wall zip slides Spider-Man along with no stop or animation
state_items: S023
tags: spiderman1,spiderman2,web-zip,controls
created: 2026-12-22
updated: 2026-12-22
---

# 0054 — The wall web zip clashes with the game's own R1 zip

Reported in the running game 2026-12-18 (Fedora; `~/.config/spiderman1/bug-reports/20261218-155209-*`, with state and
pad recording), the control design added 2026-12-22.

- Clash: the mod's zip up a wall and the game's zip up to the ceiling both sit on R1.
- Feel: the wall zip should work like the game's own zip: Spider-Man stops, plays the zip animation, then travels.
  Today the crawl is only carried faster (`spider::WebZip`).

## Wanted
Settled 2026-12-22 in talk with the user, who offered R1 held or R2 for the wall zip:
- On a wall, R2 zips up the wall. It is free there: crawling reads neither shoulder button, and clinging still R2 finds
  nothing along a bare wall (decomp `docs/notes/web-zip.md`). Where the game's own R2 does find a surface ahead, such as
  a ceiling over the wall, the game's zip runs.
- On a wall, R1 is the game's again: the zip off the wall to the wall or ceiling facing it. The mod no longer reads R1.
- R2 off walls stays the game's swing. The aimed zip is L1 and R1 (0055).

This replaces the first idea of a tap and a hold on R1, which would have delayed the game's own zip on every press.

## Built
`spider::WebZip` starts the game's own zip state up the wall on R2 and leaves R1 alone (decomp `docs/notes/web-zip.md`).
Seen in hidden runs from saved states, 2026-12-22: he stops, plays the start animation 0x104 and the flight 0x10E, flies
115 units per frame and lands clinging, with no overshoot. Spider-Man 1: 1680 units up the tall wall. Enter Electro: 1184
units. In the report's own state R1 again zips off the wall to the wall facing it.
