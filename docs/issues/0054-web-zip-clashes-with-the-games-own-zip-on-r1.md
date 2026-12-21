---
id: 54
title: The wall web zip clashes with the game's own R1 zip and lacks its stop and animation
status: open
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
- Tap R1: the game's zip up to the ceiling.
- Hold R1 on a wall: zip up the wall.

A tap can only be told from a hold after a short wait, so on a wall the ceiling zip fires on release. Away from a wall
R1 stays as the game has it, with no delay.
