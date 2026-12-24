---
id: 66
title: Near walls wave, step between pieces and show the sky through a crack
status: fixed
symptom: above native scale, a building's window lines wave and jump between pieces, a corner sticks out of its outline and a sliver of sky shows between two faces
tags: spiderman1,spiderman2,render,places
created: 2026-12-24
updated: 2026-12-24
---

# 0066 — Near walls wave and crack

User, 2026-12-24, on the glass building at the left where `l1a2_t` starts: "Really rough", "warped badly and has a seam", and a second mark
at the glass's top left corner.

## Cause

The games split a face near the eye into a grid of small ones (decomp `docs/notes/split-faces.md`). `Split_fill` projects the grid from view
positions rounded to whole units and cuts the texture coordinates to whole texels, so a piece's corner lies a pixel or two off the face. It
then masks the SXY word, so psxport kept neither a place nor a depth for it: the pieces were drawn on whole pixels with flat texture mapping
and no depth test, beside faces that have both. At 1x that is the console's look; at 8x it is a wave of eight pixels.

The top left corner was two things. The narrow pane over a wider one, and the lighter column of the frame that ends behind the glass, are the
level's own shape: the 4:3 picture at 1x has them. The jagged step over the lower pane was a grid corner out of place.

## Fix

`render::SplitGrid::fillFirst` / `fillSecond` run the guest's fill, then give each grid vertex the place, depth and texel fraction it has on the
unsplit face, from the corners' own projections, and the corners' draw site, so the pieces are depth-tested as the face would be. The outer
edges still overlap the next face, by a quarter of a pixel instead of a whole one. At native scale nothing changes.

## Seen

2026-12-24: the user's view at 2400x1080 before and after; the same building by the aimed view at 4:3, 1x (byte-identical before and after) and
8x; three near walls in the first game and two in Enter Electro at 1920x1080. Every interval of a run still replayed, none refused. The whole
run costs 0.7 % more instructions at 3840x2160.
