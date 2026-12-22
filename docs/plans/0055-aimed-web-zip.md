---
id: 55
title: Aimed web zip on R1, over the game's own targeting mode
status: in-progress
created: 2026-12-22
---

# 0055 — Aimed web zip on R1, over the game's own targeting mode

Asked for 2026-12-22: an aiming mode in which the player targets a surface, then presses R1 to zip to it. The same day
the user passed on a claim that the original zips on forward and L2.

## What the game already has
Read from Spider-Man 1's code (decomp `docs/notes/web-zip.md`):
- Holding L1 opens the targeting mode, whose marker changes colour over a surface in reach. R2 there swings from the
  surface if it can, else zips to it. He has to be standing or clinging still.
- Forward zip: R2 where no swing anchor is found zips to a wall ahead.
- L2 does not zip in this version.

Tried in play by the user 2026-12-22: aiming works, but R2 only ever swung from the aimed surface, never zipped to it,
and a swing does not help to get up a wall faster. The code agrees: from 0x200 to 0x1000 units a wall counts as a swing
anchor, and the zip is left with surfaces closer than that or steeply above.

## Design
- R1 in the targeting mode always zips to the aimed surface, never swings, through the game's own zip state, so its
  stop, animation and landing come with it. R2 there stays the game's.
- It must serve climbing. From the ground or another wall, aiming high on a wall lands Spider-Man there, clinging. While
  clinging, aiming at a point further along the same wall zips along it, which `Zip_validate` refuses today: that case
  goes through the wall zip of issue 0054.
- The marker shows what R1 will do, a zip in reach or none; its colour today answers for the swing too.
- Built on the game's targeting mode, not a second one. The wall zip outside it is R2 on a wall (0054).
- In both titles. Done when the player can aim at a high point of a wall from the street and from the wall itself, press
  R1 and end clinging there.

## State
Built in `spider::WebZip`, both titles. Seen 2026-12-22:
- along his own wall, both titles: L1, aim up, the marker turns green, R1, and he ends clinging at the aimed point;
- from the ground to a point on the floor, both titles: he lands standing there;
- with nothing in reach the marker is red and R1 does nothing.

Still to be seen: from the ground, or from another wall, onto a wall.
