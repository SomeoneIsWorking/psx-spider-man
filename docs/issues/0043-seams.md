---
id: 43
title: Spider-Man's model shows light seams along its polygon edges above native scale
status: fixed on branch
symptom: at ires 0 (8x), thin background-coloured lines run along the edges of Spider-Man's polygons (back, arms, legs); the native device render has none
tags: spiderman1,render,places
created: 2026-11-21
updated: 2026-12-05
---

# 0043 — Seams

User, 2026-11-21, Fedora (feedback report `20261121-104045-seams`, Spider-Man): "Seams"

## Reproduction

The report's `state.bin` is state format 1 and no longer loads. Reproduced on HEAD `077cfdb` (psxport `d92e3168`)
from boot: `warp l1a2_t`, gameplay, `ires=0`, `PSXPORT_PRESENT_SINK=3840x2160`; and on the report's own scene by
replaying its `repro.pad` to pad frame 1634 (the "FOLLOW THE SPIDEY COMPASS" rooftop of `l1a1_t`). Every crack
shows the background behind the model.

## Cause

psxport `runtime/cpu/executor_state.cpp` / `guest_interpreter.cpp`: a guest `MTC2` or `LWC2` into the SXY FIFO went
through `Gte::writeData`, which puts the entry on its word's pixel, so the place the word carried was dropped. The
plain face writer `0x8007C4D8` stores vertex 0 with `SW` (place kept) and vertices 1-3 by `LWC2`/`MTC2` into
SXY0-SXYP, NCLIP, then `SWC2` (place lost), so a shared vertex drew at its sub-pixel place in one face and on its
whole pixel in the next. A frame's draw list had one placed vertex in 463 of 518 polygons.

## Fix

psxport `fan/spiderman` `9a5f78a4`: `ExecutorState::moveToGte`/`loadToGte` hand a carried place (and its site) to
the entry through `Gte::moveData` (`docs/presentation.md` Sub-pixel place, Who keeps it). After it, 423 of 494
polygons have every vertex placed and 364 share one site.

Shown 2026-12-05 from one saved `l1a2_t` gameplay state, present 90 (`ires=0`, 3840x2160): HEAD draws the seams, the
fix draws none, two runs of the fix identical; the in-between present 91 is clean too; the report's replayed scene at
pad frame 1634 matches. Tomba 2 (shore opening state, frame 40) presents identically with and without the change.
A `SWC2` of a moved entry now notes the site that placed the word, as `SW` of it already did. A probe logging every
store this re-attributes (placer differing from the storing function) found only Spider-Man's (`0x8007B628`,
`0x8007B9CC`, `0x8007BE90`, `0x8007C2AC` stored by `0x8007C4D8`) and none in Spyro 1 (Artisans, Stone Hill, Town
Square, the balloonist), Spyro 2 (Summer Forest, Glimmer), Spyro 3 (Sunrise Spring, Sunny Villa) or Tomba 2 (the
shore, the Mouse Village, the Tower of Courage), so no other title's depth marks change.
Lands on `main` with the psxport change.
