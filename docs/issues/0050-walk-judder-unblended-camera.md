---
id: 50
title: Spider-Man 1 in-betweens draw through an unblended camera
status: open
symptom: the player reports that the walking motion judders
state_items: S008
tags: interpolation,walk
created: 2026-12-15
updated: 2026-12-15
---

> **User report 2026-12-15:** the player saw Spider-Man's walking judder.

# 0050 — Walk judder not reproduced

## Measured (ires=0, fps60=1, 3840x2160 sink, unpaced, level `l1a2_t`, d-pad up held)
- Logic: the player record (0x800B5268) advances a constant 2293 position units and one animation frame (+0x124, 19-frame cycle) per
  logic tick over 40 consecutive ticks (the `pos` rows of scratch/fix2026/k3/run.log).
- Cadence: `[playcheck] cadence` 0.50 logic ticks per vblank in 3799 of 3830 vblanks (steady 30 fps); 1900 of 1906 in-betweens shown,
  0 drawn as their record, `[motion]` objects 13 of 164623 draws unpaired, poses 836 blended and 31 drawn as the later tick.
- Pictures: all 24 presents of 12 ticks (fps60dump, scratch/fix2026/k2_sheet.png) show the in-between landing halfway between its
  neighbouring real presents (feet y 589, 607, 626, 646, 667), no snapping or stepping.

## Not measured
Pacing on the player's display (`[playcheck] presents:`) needs the player's own session; if the judder is there it is not seen here.

## Reproduced 2026-12-15 (second pass)
The first pass held d-pad up at the `l1a2_t` start, which pushes Spider-Man into the railing: 2293 units (0.56 world
units) per tick and a camera that does not move. Holding right from the same state walks 20 world units per tick
with the camera following. Players' settings (psxport a63af5a1: aspect 3, fps60), ires=0, 3840x2160 sink, unpaced,
`preseq` of 16-40 presents (scratch/webzip/j1, j2; `judder.py` measures the shift of a background band between
presents and Spider-Man's red centroid):
- The world steps only on real presents. Between a real present and its in-between the background moves 0 px; from
  the in-between to the next real present it moves 35-43 px (quarter scale), every pair.
- Spider-Man's screen x alternates instead of moving steadily (centroid x 750, 758, 749, 758, ...): his own motion
  blends while the view does not.
- The same at 4:3 (aspect 0): 0 / 35-42 px. Widescreen is not the cause.

So every in-between draws through the same camera as one of its neighbouring real presents, not a blend. The camera track blends `Camera_current`
(0x800B591C) +0x74 rotation and +0x4 position at `Render_walk`'s entry, but `Render_walk` recomputes the view
before it draws: `FUN_8005A54C(&0x800B5834, 0)` and `FUN_8007136C(0x800B5834)` (the camera object 0x800B5834),
then `View_publish(window, 0x80098B00, [0x800B54A8]+0x70)`, which re-derives +0x74 from +0x34. The blended
words are overwritten before any draw reads them.

Next: reverse `FUN_8005A54C`/`FUN_8007136C` and blend the camera object's own source fields instead of the
derived `Camera_current` words.
