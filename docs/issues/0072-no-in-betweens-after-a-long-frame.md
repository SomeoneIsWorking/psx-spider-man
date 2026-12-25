---
id: 72
title: After a frame of three fields the game shows 30 pictures a second until the next cut
status: open
symptom: at 60 fps a fight becomes 30 fps after some seconds and stays so
state_items: S009
tags: interpolation,pacing
created: 2026-12-25
updated: 2026-12-25
---

# 0072 — No in-betweens after a long frame

Seen 2026-12-25 in Enter Electro's `e6m3_t` (Electro's lightning makes a frame last three fields now and then): a film of 900 pictures has
267 that repeat the one before them, all but one after the first long frame; a film of the fight has 114 in 330. Spider-Man 1 goes through the
same code.

## Cause, in psxport

`FramePresenter::intervalLatency` (`runtime/psx/frame/frame_presenter.cpp`) raises the latency L by a field at a long frame and lets it stay
while `L <= lead + fields`. At that bound the first present of every later frame has `t = 0`. `ReplayFrame::at` makes no picture for `k < 1`,
so that present repeats the last one and only `t = 0.5` is new. The `presentseq` channel shows it: `t=0 composed=0`, `t=0.5 composed=1`, for
ever, where a steady frame is `t=0.5`, `t=1`. A cut or a held interval resets L.

## Change needed

The first present of a replayed interval must not have `t = 0`: `highest = lead + max(fields - 1, 1)`. A long frame then costs one skipped
field and the cadence goes back to `t=0.5`, `t=1`. It touches every title with a `ReplayFrame`.

Tried 2026-12-25 in a copy of psxport on the Ally, the same takes from the same states: 2 repeats of 900 and 6 of 330. Not in psxport yet.
