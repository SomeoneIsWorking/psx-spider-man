---
id: 41
title: Spider-Man 1's attract demo draws the world black with a stray yellow line across the screen
status: resolved
symptom: the attract demo shows the gunmen, a debris pile and a red marker on black, with no level geometry, and one thin yellow line from the top edge to the bottom
state_items: S008,S019
tags: render,attract
created: 2026-11-13
updated: 2026-12-15
---

> **Transcripts 2026-12-05:** filed by the main session on 2026-11-13 from its own second-machine install check ("Nobody is working on it"), not by the user; no later session traced it. Stays open.

# 0041 — Spider-Man 1's attract demo draws the world black with a stray yellow line

## Observed
Player build (psx-spider-man `main` after the two-disc launcher fix) installed on a second machine with
psxport `tools/port/remote_install.py`, launched from its `play.sh` hidden in headless gamescope at 1280x720
(`PSXPORT_PRESENT_SINK=1280x720`), player settings `ires = 0`, `fps60 = true`. About 30 s after launch the
present (`pshot`) is black except one yellow line running from x≈705 at the top to x≈830 at the bottom. About
60 s after launch the attract demo shows two gunmen, a body, a blue debris pile and a red marker, all on black,
with the same yellow line. Frame: `scratch/ally-install/attract-60s.png` (untracked).

## Expected
The demo's level geometry (rooftops, walls, floor) drawn behind the characters, and no line across the screen.

## Reach
`./run.sh` with both discs configured opens the picker; with no input at all the product reached this
attract demo. Capture with the debug server's `pshot` about 60 s in. Not yet checked on
this PC's build, at 4:3, or with `fps60 = false`, so the cause may be the widescreen culling of 0034, the
60 fps replay, or neither.

## Findings 2026-12-15
Reproduced at 4:3 with `fps60 = false` and at 16:9 with `fps60 = true` (scratch/fix2026/e_b/x2.png, a2/s30.png): the characters and the
red marker draw, the world does not, so the cause is not the 60 fps replay or the widening. The Beetle reference run from the earlier
pass (scratch/smdemo/beetle_sm1_attract.png) shows the same black demo, so the demo drawing no world is not something this port
introduces; its cause is not found. The demo used to start at once (issue 0049), which is how the player met it so early; with the title
screen fixed it now appears only after the title's idle time. Gameplay levels (warp `l1a2_t`, scratch/fix2026/k1/c.png) draw their world.

## Resolution 2026-12-15
Not a port defect: the first attract demo, `dem1`, has no world on the disc. Its script `dem1_t.trg` loads only
`Dem1_L` (11,140 bytes in CD.WAD against 346,996 for `l1a1_l`), `Dem1_O`, `Dem1_G` (two meshes) and the actors
`henchman`, `thug`, `expgrnd`; the device's own VRAM during it holds only the actors in both buffers
(scratch/demo/r6/vram.png). The front end plays `dem1`, `dem3`, `dem2`, `dem4` in that order (table at overlay
0x80166618, spider-man-decomp `docs/notes/attract.md`), so the player meets the black one first. No stray line was
seen on HEAD. What kept the player on the title instead of cycling the demos is issue 0053; with it fixed the
loop runs title, `dem1` (actors on black), menu, `dem3` with its rooftops (scratch/demo/r4/sheet.png).
