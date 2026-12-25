---
id: 70
title: Enter Electro at 60 fps
status: in-progress
created: 2026-12-25
---

# 0070 — Enter Electro at 60 fps

User request, 2026-12-25: interpolate the second game as the first is. The trailer (0067) waits for it: the published one showed 60 fps
in the first game only and was deleted, and no new one is made before this is done.

## Design

As in Spider-Man 1 (`titles/spiderman1/`): the title owns its frame loop, and an in-between is the game's own draw section run
again with the camera, the objects and the poses blended halfway, then rolled back.

1. Own the loop: read Enter Electro's frame loop and its cadence, and end each logic frame on the field its clock reached.
2. Match the owners by code: `Render_walk`, `Camera_update`, the object lists, the articulated records and the poses. Many routines
   are Spider-Man 1's instructions at other addresses. Names go to the symbol map of the decomp side first.
3. Code both games need moves to the shared `game/`, with each title's addresses as data; no copy of the first game's files.
4. The defects of issue 0069 must not come back here: the camera is blended once, and his turn (+0x160) is blended.

## Done (2026-12-25)

- The replay is `game/replay/`, one code for both games over each title's `replay::Layout`. Both defects of 0069 stay fixed.
- The frame driver already ended its loop on two fields. A gameplay frame whose work crosses a field edge is now one present of all its
  fields (`executeGameplayFrame`, both games), not a one-field present in the middle of the work.
- A script that lets the camera go puts the eye at Spider-Man in one update while the orientation only eases. The in-between showed a view
  of neither side; it is a cut now, in both games (`e2m1_t`, `e3m0_t`, `l2a1_t` looked at).
- Films at 960x540 of a run, swing, fall, climb, fight, pause, level change and three opening scenes: he, the camera, enemies and the world
  move on every picture. The part of a step that alternates (0 is even, 1 is 30 fps): swing 0.11 to 0.26, fall 0.11, climb and street 0.12
  to 0.36. Spider-Man 1's height in the fall: 0.14.
- The Picture page offers 60 FPS in Enter Electro.

## Left

- Issue 0072: after a frame of three fields the picture stays at 30 a second until the next cut. The change is psxport's, one line, tried.
- Issue 0071: textures that scroll move at 30 fps.
- Doors inside a level were not filmed.

## Done when

Spider-Man, the camera, enemies and the world move on every picture while he runs, swings, falls and climbs, measured with psxport
`tools/port/film_motion.py`; cuts and doors do not smear; the menu offers the option in both games; the README and S009/S016 say so.
