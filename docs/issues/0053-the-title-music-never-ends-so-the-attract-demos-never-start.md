---
id: 53
title: The title music never ends, so the title holds forever and the attract demos never start
status: fixed
symptom: with no input the PRESS START title stays up past 75 s; retail goes to the first attract demo when the title track ends
state_items: S002,S004
tags: attract,cd,title,music
created: 2026-12-15
updated: 2026-12-15
---

# 0053 — The title music never ends, so the attract demos never start

## Cause
`Sys_service` (0x8005E234) ends a music track by polling GetlocP: it only takes the position when `CdLastCom()`
(0x80086BF0) returns 0x11. `CdLastCom` reads `Cd_lastCommand` 0x800B3B31, which the retail `CD_cw` stores and the
title's `StockLibcd` binding replaces; `libcdWorkArea` named the Setloc and Setmode bytes but not that one, so it
stayed 0, `Music_sector` 0x800B4F10 never advanced (0x1364F against end 0x14A8F while the drive's position moved),
`Music_playing` 0x800B4EE8 stayed 1 and the title never returned. In-game tracks end and requeue through the same poll.
Spider-man-decomp `docs/notes/attract.md`.

## Fix
`titles/spiderman1/platform_facts.h`: `libcdWorkArea.lastCommandAddress = 0x800B3B31`.
Observed (scratch/demo/r3, r4): `Music_sector` climbs 2.5 sectors per field and reaches the end; the title gives way to
`dem1_t` (Demo_playback 1) about 37 s after it appears, then the menu, then `dem3_t` drawing its rooftops.
