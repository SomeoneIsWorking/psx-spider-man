---
id: 73
title: Walls and ceilings next to the camera end at the 4:3 lines
status: resolved
symptom: at 16:9, with Spider-Man high on a wall or under a ceiling, the ceiling and the lights in it stop at the edges of the 4:3 picture and both sides are black
tags: spiderman1,spiderman2,widescreen,culling
created: 2026-12-25
updated: 2026-12-25
---

# 0073 — Walls and ceilings next to the camera end at the 4:3 lines

Seen in a scan of every level: `l1a3_t` of Spider-Man and `e2m3_t` of Enter Electro.

**Cause.** An object with a vertex nearer than 0x8B has its marked faces (flag 0x80) cut at the picture's edges and drawn in 4 by 4 pieces
(Spider-Man 0x80077EC8, which hands each cut polygon to 0x80079334; Enter Electro 0x80084508, 0x80085974). The side edges are written into
the code as a half-width of 256 at a focal length of 276; they never read the screen window.

**Fix.** `render::FaceClip` owns the cut and takes the half-width from the canvas. Seen in both games from the same places as before: walls, ceiling and lights reach both edges and the 4:3 part is as it was.
