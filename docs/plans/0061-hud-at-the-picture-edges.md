---
id: 61
title: The HUD sits at the edges of the wide picture
status: in-progress
created: 2026-12-22
---

# 0061 — The HUD sits at the edges of the wide picture

Asked for by the user 2026-12-22 for Spider-Man 1; Enter Electro has the same HUD.

At 16:9 the HUD keeps its 4:3 place, a margin's width inside the picture. Wanted, in play and on the pause screen:

- the health bar, the web cartridges and the ammo count against the left edge;
- the compass against the right edge;
- centred texts and menus stay centred. At 4:3 nothing moves.

Issue 0032 was about the same 2D in the retired widescreen path and is closed; this is the wanted layout on the canvas.

## State
Built as `render::HudEdges` (`game/render/hud_edges.*`), both titles: every packet of `Hud_draw` moves with the half of
the screen it lies in, and what the level timer drew stays in the middle. Seen 2026-12-22 in play and paused in both titles
at 16:9, and unmoved at 4:3. Still to be seen: the level timer and a boss's health bar, which goes to the right edge.

Beside touch controls the health bar, web cartridges and ammo count still go to the left edge (`HudRow::Top`), and the compass keeps its 4:3
place; seen 2026-12-24 at 2400x1080 in both titles. Where Punch would reach that place the compass moves in until it is clear of the buttons
(`clearOfButtons`); seen 2026-12-24 at 1920x1080 in both titles and at 1920x1200 in Spider-Man, clear of Punch and the stick.
