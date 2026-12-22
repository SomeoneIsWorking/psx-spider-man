---
id: 58
title: A save state loaded at boot stops Spider-Man 1's field clock
status: resolved
symptom: after a save state is loaded in a fresh process, holding L1 never opens the aiming mode, and whatever waits on the field counter stands still
state_items: S002
tags: spiderman1,savestate,field-clock
created: 2026-12-22
updated: 2026-12-22
---

# 0058 — A save state loaded at boot stops the field clock

Seen 2026-12-22 while trying the aimed zip from saved states: `fieldCounter` 0x800B5468 and the clock 0x800B546C keep
one value over many steps, and a frame's length word (player +0x80) is 0.

## Cause
The guest's VSync callback 0x8005E510 counts both. `FrameDriver` holds the registered address on the host
(`vsyncCallback_`), set when the boot registers it, and a state does not carry it: a state loaded before the boot got
there runs on with no callback.

## Fix
`FrameDriver::deliverField` takes the callback, the only one the game registers, when none is held and the field counter
is not zero, which it can only be after the registration. Seen 2026-12-22 from two saved states: the counter runs and L1
opens the aiming mode.
