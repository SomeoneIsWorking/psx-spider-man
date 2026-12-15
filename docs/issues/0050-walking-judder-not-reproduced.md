---
id: 50
title: Spider-Man 1 walk judder is not reproduced in unpaced runs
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
