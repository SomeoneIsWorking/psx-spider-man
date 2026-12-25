---
id: 71
title: Scrolling textures move at 30 fps while the scene moves at 60
status: open
symptom: at 60 fps the electricity on Electro's dome moves on every second picture only
state_items: S009
tags: interpolation,material
created: 2026-12-25
updated: 2026-12-25
---

# 0071 — Scrolling textures move at 30 fps

Seen 2026-12-25 in Enter Electro's `e6m3_t` (difference images of neighbouring pictures, 960x540): Spider-Man, Electro, the saucer and the
camera move on every picture; the electricity drawn on the dome changes on every second one. Its place on the screen is right.

`game/replay/` blends the camera, the objects, their turns and their poses. It blends no texture coordinates or frames, in either game, so
any surface that moves by its texture alone keeps the later tick's texture in an in-between.

Next: find what moves the dome's texture (coordinates in the model's faces, a texture window, or an upload per frame; an upload cannot be
halved). Coordinates that the draw reads become another `spider::replay` motion track, wrapping at the texture's size.
