---
id: 45
title: Spider-Man's foot is hidden by the rooftop wall face the slot order draws after him
status: wontfix
symptom: standing at the l1a1_t parapet, Spider-Man's lower leg disappears behind the wall's inner face; the native device render shows the same
tags: spiderman1,render,depth
created: 2026-11-21
updated: 2026-12-15
---

# 0045 — Spider-Man's foot is hidden by the rooftop wall face the slot order draws after him

User, 2026-11-21, Fedora (feedback report `20261121-104128`, Spider-Man): this needs depth: Spider-Man's leg is inside the brick wall

User, 2026-12-15, Fedora: the leg is drawn over the wall rather than inside it, and only real depth would fix it; dropped.

## Reproduction

The report's `psx.png` (the device render of the same frame) hides the foot too, so this is the retail painter
order: each face goes into the OT at its own max depth plus a bias, and the wall face sorts after the foot. The
report's `state.bin` is state format 1 and no longer loads, and its `repro.pad` replayed from boot (pad frames
1500-2160, HEAD and the branch alike) walks elsewhere and never stands at the wall, so the exact frame is not
reproduced yet.

## Work

Native depth (psxport `docs/presentation.md` Depth) for Spider-Man 1, landed 2026-12-06 with psxport `d23a3c06`,
which gives the plain face writer's moved vertices their places and the site that placed them.
The packed and flagged projection passes (`ScreenCull`, `0x8007B798`/`0x8007B9CC`/`0x8007BBD4`/`0x8007BD04`) open a
`DepthUnit` (1/16 for the 16-bit lists, which project at 16x the units their sort reads). A primitive's site is the
function that placed its packet vertices: the packed lists' faces are stored by the guest writer `0x8007C4D8` but
keep the projector's site, so `0x8007B798`/`0x8007B9CC` are marked; the flagged lists' faces are stored by the native
`FaceWriter` (`0x8007F394`), which is marked itself. Both are `DepthOrder::Polygon` with a 4-unit bin (one OT slot:
the faces sort at `z & ~3`).

Shown active from a saved `l1a2_t` state (present 90): with depth on, 378 pixels differ from `PSXPORT_DEPTH=0`;
without the `FaceWriter` mark 235 do, so the flagged world faces now test too (143 pixels more, at overlapping
edges of the fence and the far buildings); nothing in the frame breaks.

Open: show it on the wall frame. `l1a1_t` arrives in its intro flyby, and a title warp to a spot needs the player
object's position, which is not reversed yet. Not expressed: the additive fog overlay of a face that loses the
depth test still draws in slot order (`FaceRun::fog`).

Dropped 2026-12-15 at the user's word; the native depth above stays.
