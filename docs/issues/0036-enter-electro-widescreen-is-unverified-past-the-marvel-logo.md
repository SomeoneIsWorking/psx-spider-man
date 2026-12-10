---
id: 36
title: "At 16:9 Enter Electro's margins drop the world's polygons"
status: resolved
symptom: at 16:9 buildings, ledges and the near roof stop in a saw-tooth at the 4:3 edge and the margins show black where the world continues
state_items: S016
tags: spiderman2,widescreen,record
created: 2026-10-15
updated: 2026-12-10
---

> **Resolved 2026-12-10** by `render::ScreenWidening` with Enter Electro's `ScreenLayout`, after the user's report that Spider-Man's widescreen was broken too (2026-12-10). Shown below under Fix.

> **Records check 2026-12-05:** EE-04 is past (issue 0039, `af4ed2b`/`4d45c91`): Enter Electro presents its movie, title and attract DEMO levels, so 3D frames now exist. The 16:9 picture of those frames is still unverified and the projection and cull owners are still not reverse-engineered.

> **Transcripts 2026-12-05:** nothing past the records check above; no user word. Stays open.

Reproduce: `spiderman_port` headless with `aspect=1`, `pick spiderman2`, shot at frame 300. The logo is the
4:3 picture at x 86 with black margins, which is correct for a 2D screen. Nothing past it presents: the intro
STR stream waits for its first sector forever (EE-04 in `external/spider-man-decomp/docs/re-frontier.md`), so no world frame exists.

Gap: the title's projection and cull owners are not reverse-engineered. Next, after EE-04: find the
SetGeomOffset/SetGeomScreen callers and the vertex outcode pass, as issue 0034 did for Spider-Man 1.

## Survey 2026-12-10

16:9 (`aspect=3`, `ires=0`, `fps60`, sink 3840x2160, unpaced). The route was the Marvel logo, title, menu, New Game
into `e1m0_t`, then `warp e2m1_t`, pause, and `warp e3m1_t` (`scratch/smws/sm2survey.sh`).

| screen | finding |
|---|---|
| Marvel logo, title, menu | centred 4:3 picture with black bars |
| `e1m0_t`, `e2m1_t`, `e3m1_t` play | the margins draw the scene, but whole polygons there are culled: buildings are cut, and the near roof ends in a saw-tooth at the 4:3 edge |
| pause | the whole scene is greyed (the OT pass 0x8007590C); the blue emblem backing and the emblem keep the 4:3 frame, as Spider-Man 1's pause does |

## Cause

Enter Electro's view and cull routines are Spider-Man 1's instructions at other addresses. A word-by-word compare of
the SLUS_013.78 and SLUS_008.75 images finds only their globals changed, with two exceptions:

- View_publish 0x800822F4 skips its object draws while [0x800C2618] is set.
- The subdivision seals (0x80089BBC triangle, 0x80089C1C quad) return before stepping the edges while bit 0x40 of
  [0x1F800084] is set.

The routines are View_publish, the five outcode passes (0x80087C68, 0x80087DD8, 0x8008800C, 0x800884D0,
Clip_outcodes 0x800888EC), the three flagged passes (0x8008B8F0, 0x80088214, 0x80088344), the flagged face writer
0x8008BA0C with its fog overlay 0x80089384, the guest face writer 0x80088B18 and the subdivision family
0x80089738... Each one compares against the 4:3 window at [0x800C2A78]. The other readers of the window
(0x8002BB10, 0x80033630.., 0x800362F4.., 0x80036E70, 0x80036FC0, 0x80037F38, 0x80038020, 0x8003897C, 0x80038AF8,
0x80038FC8, 0x80039054, 0x8006B688, 0x80084E40) read only near/far z, H or OFX.

## Fix

Spider-Man 1's owners moved to `game/render/` (`spider::render`) and take a `ScreenLayout` of addresses. Each title
names its own in `runtime.cpp`, and `ScreenWidening::install<layout>` installs one set of overrides per title. The
seal re-flags its grid words only at 16:9, so at 4:3 the words keep retail's flags.

Evidence (`scratch/smws/`; pixel AE, 3840x2160 pshots, 12 shots 10 fields apart from a saved state):

- Each binary's two runs are pixel-identical on every shot, before and after, in `e2m1_t` and `e3m1_t`.
- Before vs after differs on every shot, by 0.4-5.2 % of the pixels, all in the margins. See
  `e1m0_*`, `e2m1_before.png`/`e2m1_after.png` and `e3m1_before.png`/`e3m1_after.png`.
- The override differential at 4:3 (`PSXPORT_OVERRIDE_DIFF`, 120 fields in `e2m1_t`) matches retail in memory on
  every sampled call of all six overrides that run. The only differences are in the scratch registers v0/v1.
- Spider-Man 1's `l1a2_c` and `l2a1_a` shots are pixel-identical to the binary before the move.
