---
id: 62
title: The comic cover before a chapter lasts two minutes and answers a press late
status: resolved
symptom: starting a new game or a chapter hangs on the comic cover; a press ends it only after a second or more; loads feel slow
state_items: S020
tags: spiderman1,load,pad
created: 2026-12-24
updated: 2026-12-24
---

# 0062 — The comic cover before a chapter lasts two minutes

Found while checking a player's report on v0.2.1 (launcher report 213231) that level loads are slow.

## Cause

Five chapters (1, 2, 4, 5 and 7) open with a comic cover. `FUN_800101cc` shows it and polls `Pad_read` 0x8006B514 until
Start or Cross, or until 300 fields pass (5 s). The loop has no field wait of its own.

`LoadFloor` replaces `Pad_read` for every caller and runs the original through a nested call. The executor does not count a
nested call's cycles against the calling loop, so the loop's own dozen instructions had to use up a whole field's cycles
before a field passed. Each field cost tens of thousands of polls.

In v0.2.0, v0.2.1 and v0.3.0 (since 3dfb382). Main's marketing still (0x8002C74C, 1800 fields) polls the same way.

## Fix

`LoadFloor` ends the turn at a poll of either screen too, and the frame driver shows one field for it. The boot floor's
fields stay hidden. With loading removal off, the boot floor's polls pass one shown field each as well.

## Shown, on the Ally, at real speed

Guest field counter 0x800B5468 against the clock, on the cover of chapter 1:

| build | one field takes | the cover left alone |
|---|---|---|
| before the fix | 0.42 s | about 126 s (computed; 9 s watched) |
| v0.3.0 on the interpreter, as Windows ran it | 0.49 s | about 147 s (computed; 9 s watched) |
| with the fix | 1/60 s | 5.0 s (watched to its end) |

With the fix, Start during the cover starts the load within 0.05 s, and `l2a1_t` goes through its cover and movie into the level.

## Not shown

The marketing still, which was only read in the code, and a real Windows machine.
