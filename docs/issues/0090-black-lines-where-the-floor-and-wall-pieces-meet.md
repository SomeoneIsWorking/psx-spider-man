---
id: "0090"
title: "Black lines on the floor and wall of the bank's corridor"
status: open
symptom: "at the start of l1a4_t, thin broken black lines run across the floor and up the right wall"
state_items: []
tags: [spiderman1,render,seam,user-report]
created: 2027-01-01
updated: 2027-01-01
---

The user asked about the lines on 2027-01-01 from a picture of the corridor `L1A4_T` starts in: one level line on the floor, one going up the
right wall from its end, both about a pixel thick and broken in places.

Seen in v0.4.2 and on HEAD in the same place, 16:9, from `warp l1a4_t` and about 100 fields of standing still.

Shown at the default internal resolution (1x), 16:9 and 4:3. At auto resolution only small dark specks were left on the right wall.

## Cause

`FaceClip` (`game/render/face_clip.cpp`, `PieceWriter::vertex`), the port's own cut of near faces, in two ways:

- It rounded a piece's vertex to the nearest pixel where the GTE cuts it down. The floor's shared corner at y 374.8 was 375 in the cut piece
  and 374 in its uncut neighbour: one empty row.
- It cuts a face into 4 by 4 pieces and left the new vertices on the shared edge where they fell. The neighbour has none there, so rounding
  opened single-pixel holes up the wall. Retail steps such vertices one pixel outward on its split faces (`SplitGrid`).

The floor line comes from the port: retail cuts no floor (read from its code, issue 0085). Whether the original shows specks on the wall was
not looked at on a console.

## Fix, 2027-01-01

A piece's word is its place cut down to the pixel, and the inner vertices of a cut piece's outline are stepped outward as `SplitGrid` does it.

Looked at on Linux, standing still at the start of `L1A4_T`, 16:9: no lines or specks at 1x or at auto resolution (4K). Not looked at: 4:3 after
the fix, the camera moving, other levels, glass next to the camera, Enter Electro, which shares the code.

Left: seen gone by a player.
