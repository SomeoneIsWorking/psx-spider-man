---
id: 49
title: The title screen never shows and the attract demo starts as soon as the movies end
status: fixed
symptom: after the logo movies the game goes straight into the attract demo instead of waiting on the PRESS START title screen
state_items: S008
tags: attract,cd,title
created: 2026-12-15
updated: 2026-12-15
---

> **User report 2026-12-15:** the player saw the game jump into the attract demo right away instead of idling at the title first.

# 0049 — The title screen never shows and the attract demo starts as soon as the movies end

## Cause
The shell's title step (overlay code at 0x80165498, called from the front-end loop at 0x80165508..0x80165518) starts the title
music with `FUN_8002B8B4(0x43, 0xD, 0)`. That routine first issues CdlSetmode through `CdControlB` (0x80086CA8) and treats the
result byte at `gp+0x720` (0x800B4F14) as success when non-zero (0x8002B518..0x8002B528 sets `[gp+0x6FC]`, 0x8002BA64..0x8002BA78
sets `[gp+0x6F4]` = 0x800B4EE8, "music is playing"). The title loop (0x80165518) waits for Start only while 0x800B4EE8 is non-zero;
at zero it stores `[0x800B56F4] = 0x385` and returns, and the front end then takes the demo route (0x80165814..0x80165874 writes
`dem1_t` into the level name 0x800A568C and sets Demo_playback 0x800B5778).

psxport's stock libcd answered every command except the TOC and GetlocL queries with an all-zero result, so the status byte read 0,
the music never "started", and the title ended on its first poll. Observed: 0x800B4EE8 was never written non-zero in a 25 s run,
and the demo (level `dem1_t`) started at displayed field 1955 with no title screen.

## Fix
psxport 9c469796: `beginStockCommand` answers every other command with the drive status byte (`cdc.stat`), as the hardware does.
Observed after: 0x800B4EE8 = 1, the PRESS START title (scratch/fix2026/c1/t40.png) holds with no input for 40 s of run time, no demo.
