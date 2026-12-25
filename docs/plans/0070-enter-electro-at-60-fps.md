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

## Done when

Spider-Man, the camera, enemies and the world move on every picture while he runs, swings, falls and climbs, measured with psxport
`tools/port/film_motion.py`; cuts and doors do not smear; the menu offers the option in both games; the README and S009/S016 say so.
