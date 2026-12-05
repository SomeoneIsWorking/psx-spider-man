---
id: 44
title: At 16:9 the near rooftop floor of Spider-Man 1 ends in a saw-tooth edge in the margins
status: open
symptom: the floor polygons near the camera stop in a jagged edge inside the 16:9 margins and the sky shows below them
tags: spiderman1,widescreen,culling
created: 2026-11-21
updated: 2026-12-05
---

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

Native bodies of both writers comparing against `ScreenBounds`, as `FaceWriter` does for `0x8007F394`. Both are
recursive hand-written assembly (276 and 598 instructions, 46 calls into the split helpers `0x8007EF20`..`0x8007F1D4`);
not started.
