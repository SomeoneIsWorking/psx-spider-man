---
id: 68
title: The game over screen darkens only the 4:3 middle
status: open
symptom: at 16:9 the dark blue shade of GAME OVER with RETRY and QUIT covers the 4:3 middle only; the scene goes on undimmed at both sides, and the streak behind SELECT ends at the same line
tags: spiderman1,widescreen,game-over,ui
created: 2026-12-25
updated: 2026-12-25
---

# 0068 — The game over screen darkens only the 4:3 middle

Seen 2026-12-25 while looking for trailer scenes, in Spider-Man at 16:9 in ten levels (l1a3, l3a1, l3a3, l5a1, l7a3, l7a4, l8a5, l8a6 and
others): dying, or losing Venom in l5a1. Not looked at in Enter Electro.

The pause screen had the same (issue 0060) and is fixed by `render::PauseScreen` on `Pause_drawBacking` and `Pause_drawMenu`. The game over
text is drawn by `Pause_drawMenu` too (decomp `docs/notes/hud.md`), so its shade is drawn elsewhere or with a packet that `corners` in
`game/render/pause_screen.cpp` does not know. Not traced.
