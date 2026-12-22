---
id: 60
title: The pause screen's backing stops at the 4:3 edges
status: resolved
symptom: paused at 16:9, the middle of the picture is blue with the red emblem behind it and the sides are the plain grey scene; the streak behind the lower menu bar ends at the same line
state_items: S016
tags: spiderman1,spiderman2,widescreen,pause,ui
created: 2026-12-22
updated: 2026-12-22
---

# 0060 — The pause screen's backing stops at the 4:3 edges

Reported by the user in Spider-Man 1, v0.2.1 at 16:9, 2026-12-22. Issue 0036's survey saw the same backing in Enter
Electro.

The grey pass covers the whole canvas, and so does the band behind the menu box. The blue backing with the emblem and the
lower bar's streak are 4:3 pieces drawn in the middle.

Wanted: the backing covers the whole picture, the streak runs to the edge, and the emblem keeps its shape and size.

Fixed by `render::PauseScreen` (`game/render/pause_screen.*`): the backing is a mesh whose outermost vertices lie on the
screen's sides, and only those move to the canvas edges, as does the outer end of the streak. The emblem's own vertices
are inside and stay (decomp `docs/notes/hud.md`).

Shown 2026-12-22 in both titles at 16:9 from saved states; at 4:3 the pause screen is as before.
