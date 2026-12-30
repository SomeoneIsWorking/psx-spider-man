---
id: "0086"
title: "Mouse aim falls back to a stick push at the side, and drops small movements"
status: open
symptom: "aiming a web with the mouse turns at a fixed speed once the aim is a quarter turn from where he faces"
state_items: []
tags: [input,mouse,camera,user-report]
created: 2026-12-30
updated: 2026-12-30
---

The user expects the aim (L1), and so the aimed web zip, to follow the mouse's own counts and not an imitated right stick.

Read in `StickCamera::aim`, 2026-12-30: each count is added straight to the game's aim words, one unit (4096 to a turn) at 100 % sensitivity,
with no stick in between and no acceleration of the port's. Two places fall short:

- Past `kAimLimit` (a quarter turn to either side) the rest of the movement is dropped and the pad gets a full push of the stick, so the game
  turns his body at its own fixed speed. The rest should turn his body by the same angle.
- `writeWord` rounds the sum each tick. Under 100 % sensitivity a slow movement (one count at 25 %) rounds to nothing. The fraction should be
  kept for the next tick, as `psx::input::MouseTurn` does.

To do before the release that carries the camera, once the work on 0078 in the same file has landed.
