---
id: 48
title: Spider-Man 1 crashes (SIGFPE) when a billboard's two projected vertices coincide
status: resolved
symptom: skipping the l2a1_t intro with X kills the product with SIGFPE; no log line, the window closes
state_items: S008
tags: spiderman1,crash,culling
created: 2026-12-10
updated: 2026-12-10
---

# 0048 — A zero-length billboard divides by zero

Found 2026-12-10 while reproducing the user's report that Spider-Man's widescreen was broken too (2026-12-10): `warp l2a1_t` from
the attract demo, then X and Start through the level's intro, kills `spiderman_port` with SIGFPE
(`coredumpctl`: `clipBillboards` under `DrawReplay`'s replay of `Render_walk`). Same on psx-spider-man `4b6c314`
with and without the widescreen change of issue 0044, in three runs.

## Cause

`ScreenCull`'s native billboard arm of `Clip_outcodes` (0x8007C090, `titles/spiderman1/screen_cull.cpp`
`clipBillboards`) divides the entry's across/down vector by its length from the guest's square root. Two coincident
vertices give length 0. Retail's hand-written `div` at 0x8007C140 / 0x8007C154 has no zero check and the R3000 does
not trap: LO is -1 for a non-negative numerator. The native body used C++ `/`, which traps on x86-64.

## Fix

Both quotients go through psxport's `psx::cpu::quotient`, the R3000 DIV result. Shown 2026-12-10: the state
`l2a1_b` (lane scratch `smws/states2`) loaded and X, X, Start, Start pressed; the binary without the fix dies
with SIGFPE, the fixed one reaches the level (`scratch/smws/identity.txt`, `crash.sh`).
