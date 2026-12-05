---
id: 45
title: Spider-Man's foot is hidden by the rooftop wall face the slot order draws after him
status: open
symptom: standing at the l1a1_t parapet, Spider-Man's lower leg disappears behind the wall's inner face; the native device render shows the same
tags: spiderman1,render,depth
created: 2026-11-21
updated: 2026-12-05
---

# 0045 — Spider-man's leg inside the brick wall

User, 2026-11-21, Fedora (feedback report `20261121-104128-this-also-needs-some-sort-of-depth-because-spide`, Spider-Man): "This also needs some sort of depth because spider-man's leg is inside the brick wall right now"

## Reproduction

The report's `psx.png` (the device render of the same frame) hides the foot too, so this is the retail painter
order: each face goes into the OT at its own max depth plus a bias, and the wall face sorts after the foot. The
report's `state.bin` is state format 1 and no longer loads, and its `repro.pad` replayed from boot (pad frames
1500-2160, HEAD and the branch alike) walks elsewhere and never stands at the wall, so the exact frame is not
reproduced yet.

## Work

Native depth (psxport `docs/presentation.md` Depth) for Spider-Man 1, on branch `fan/spiderman` (needs psxport
`fan/spiderman` `86bc414f`, which gives the plain face writer's vertices their places and one site): the packed and
flagged projection passes (`ScreenCull`, `0x8007B798`/`0x8007B9CC`/`0x8007BBD4`/`0x8007BD04`) open a `DepthUnit`
(1/16 for the 16-bit lists, which project at 16x the units their sort reads) and are marked `DepthOrder::Polygon`
with a 4-unit bin (one OT slot of the faces' sort). Shown active from a saved `l1a2_t` state (present 90): with depth
on, Spider-Man's own overlapping parts order by depth (235 pixels differ from `PSXPORT_DEPTH=0`), nothing else in
the frame changes, and the report's replayed rooftop frames show no breakage.

Open: show it on the wall frame (a title warp to a spot, or a newer report state). Not expressed: the additive fog
overlay of a face that loses the depth test still draws in slot order (`FaceRun::fog`).
