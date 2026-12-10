---
id: 44
title: At 16:9 the near rooftop floor of Spider-Man 1 ends in a saw-tooth edge in the margins
status: resolved
symptom: the floor polygons near the camera stop in a jagged edge inside the 16:9 margins and the sky shows below them
tags: spiderman1,widescreen,culling
created: 2026-11-21
updated: 2026-12-10
---

> **Resolved 2026-12-10** by `spider1::SplitGrid` (`titles/spiderman1/split_grid.*`), after the user's report that Spider-Man's widescreen was broken too (2026-12-10). Shown below under Fix.

> **Transcripts 2026-12-05:** the user's report (2026-11-21, "Culling") was reproduced on HEAD on 2026-12-05 (`7bc0437`); no session has landed native subdivision writers on main and the user has not said it changed. Stays open.

# 0044 — Culling

User, 2026-11-21, Fedora (feedback report `20261121-104100-culling`, Spider-Man): "Culling"

## Reproduction

The report marks the left margin (x 0-16 %, y 33-100 %). The report's `state.bin` is state format 1 and no longer
loads. Still shown on HEAD `077cfdb` (psxport `d92e3168`, after `bd9e50e` widened the vertex culls): `warp l1a2_t`
gameplay and the report's `repro.pad` replayed to pad frames 1500-2160 at `aspect=3`, `ires=0`: the floor ends in a
saw-tooth in the right margin and leaves sky under the left one.

## Cause

The remainder of issue 0034: the subdivision face writers `0x8007D978` / `0x8007DDC8` (set up by `0x8007D170`, which
loads window word 0 into s4 and 0xBFFFBFFF into s5 at `0x8007D1E0`) build the flagged words of their split vertices
against the retail window: bit 14 from the retail right edge and bit 13 from the sign of x, so a split triangle wholly
in a margin is dropped (spider-man-decomp `docs/notes/screen-cull.md`).

## Fix

The subdivision writers' words are built by the grid vertex helper `0x8007D33C` against window word 0 held in s4
(bit 14: beyond the retail right edge) and x's own sign (bit 13), and every cell is dropped when its words AND to any of
s6 = 0x6000E000. Both writers call one of two seal routines once the grid is built: `0x8007D57C` (triangle grid, words
at row r, column c ≤ r of the scratchpad grid 0x1F800000, rows 0x80 apart, columns 0x10) and `0x8007D5C0` (the square
grid); each steps the inner words of the outer edges one pixel (`0x8007D534`) and loads s6. `SplitGrid` owns both seals
natively: the same edge steps and registers, then every grid word's bits 13/14 are taken against `ScreenBounds`
(`ScreenBounds::widenedFlags`). The GPU reads only bits 0-10 of x, so a word's place does not move; only a word whose
flags change is rewritten, and its vertex place is kept. At 4:3 the bounds are retail and no word changes.

Shown 2026-12-10 (lane `smws`, psx-spider-man on `4b6c314`, psxport `54f75f8d`; hidden, unpaced, `ires=0`, `fps60=1`,
`aspect=3`, sink 3840x2160): a state saved in `l1a2_t` play and one in the `l2a1_t` intro, each loaded into the
binary without and with `SplitGrid`, four fields presented after the load, two runs of each. Runs of one binary are
pixel-identical; between the binaries only the margin differs. `l1a2_t`: the floor's saw-tooth in the right margin
and the holes in the left building are gone (`scratch/smws/l1a2_floor_{before,after}.png`). `l2a1_t`: the near
ledge in the left margin is whole (`scratch/smws/l2a1_ledge_left_{before,after}.png`). Counts in
`scratch/smws/identity.txt`.
