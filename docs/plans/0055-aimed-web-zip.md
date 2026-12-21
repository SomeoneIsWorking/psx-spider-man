---
id: 55
title: Aimed web zip on R1, over the game's own targeting mode
status: planned
created: 2026-12-22
---

# 0055 — Aimed web zip on R1, over the game's own targeting mode

Asked for 2026-12-22: an aiming mode in which the player targets a surface, then presses R1 to zip to it. The same day
the user passed on a claim that the original zips on forward and L2.

## What the game already has
Read from Spider-Man 1's code (decomp `docs/notes/web-zip.md`), not yet tried in play:
- Holding L1 opens the targeting mode, whose marker changes colour over a surface in reach. R2 there swings from the
  surface if it can, else zips to it. He has to be standing or clinging still.
- Forward zip: R2 where no swing anchor is found zips to a wall ahead.
- L2 does not zip in this version.

## Design
- Play the game's own aimed zip first (R2 while holding L1), in both titles.
- R1 in the targeting mode always zips, where R2 prefers a swing, through the game's own zip state, so its stop,
  animation and landing come with it.
- No second aiming mode is built. Tap and hold of R1 outside it are issue 0054.
- The setting's text and the control help name what each button does, as the original moves are easy to miss.
