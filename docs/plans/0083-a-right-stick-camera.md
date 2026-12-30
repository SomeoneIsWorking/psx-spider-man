---
id: "0083"
title: A right-stick camera in both games
status: in-progress
created: 2026-12-30
---

# 0083 — A right-stick camera in both games

Wish from a player's report of 2026-12-30. Model: psx-spyro plan 0252 (`Pad::cameraStick()`, one shared owner in `game/`, a setting row).

- The stick turns the follow camera through the game's own steering, `Camera_steer` (first game 0x80070368, Enter Electro 0x8007C448), so the
  game's wall handling and limits stay and the 60 fps replay blends it as any camera motion.
- Scripted camera modes (4, 5, 7, 0x14) are left alone, and so are aiming and the climbing cameras until each was looked at.
- First step: which words `Camera_steer` reads for the wanted yaw and pitch, and what pulls the camera back behind the player.

The user confirmed on 2026-12-30 that it is to be made.
