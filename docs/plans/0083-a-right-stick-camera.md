---
id: "0083"
title: A right-stick camera in both games
status: done
created: 2026-12-30
---

# 0083 — A right-stick camera in both games

Wish from a player's report of 2026-12-30. Model: psx-spyro plan 0252 (`Pad::cameraStick()`, one shared owner in `game/`, a setting row).

## Built

`game/runtime/stick_camera.*` (`StickCamera`, both titles through a `Layout`), one setting, "Right-stick camera", on by default; speed and
directions come from psxport's shared camera settings, and the mouse and a drag on the screen turn the view too (`docs/controls.md`, The camera).

- It gives `Camera_follow` the player's yaw and elevation, shows them at once (the game's own easing took a quarter of the way each tick)
  and puts the eye where the walls let the whole picture be: six rays, at once in, slowly back out.
- Looking up over a floor keeps the eye just above it and tilts only the view. On a wall the view stays on his side, on a ceiling below it.
- Aiming, L2, scripts, scenes and every scripted camera mode take the camera at once; left alone for 1.5 s while he moves, it goes back too.
- Near a wall there is only the original's answer, a closer eye and a see-through Spider-Man.

## First thoughts

- The stick turns the follow camera through the game's own steering, `Camera_steer` (first game 0x80070368, Enter Electro 0x8007C448), so the
  game's wall handling and limits stay and the 60 fps replay blends it as any camera motion.
- Scripted camera modes (4, 5, 7, 0x14) are left alone, and so are aiming and the climbing cameras until each was looked at.
- First step: which words `Camera_steer` reads for the wanted yaw and pitch, and what pulls the camera back behind the player.

The user confirmed on 2026-12-30 that it is to be made.

## Seen

2026-12-30, rows of paused steps with the stick held: rooftops (l1a2, l3a1, e2m1), a street with fights and a swing (e1m1), a train yard
(e3m1), a small room (e4m1), walls (l2a1, e6m3), ceilings (l2a2, l5a4, l6a2, l7a1, e5m2), and the fights with Rhino, Venom, Mysterio, Carnage and Electro. Running and the swing go
where the turned view points; the mouse and aiming with the right stick too.

Not perfect: at the long distance of l3a1 a chimney can hide him for a moment, since no ray finds it from there.
