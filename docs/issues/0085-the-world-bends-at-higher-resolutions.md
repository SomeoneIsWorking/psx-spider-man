---
id: "0085"
title: "The world bends at higher resolutions"
status: resolved
symptom: "with the resolution turned up the world looks bendy: the floor shifts as Spider-Man moves, buildings look odd, windows curve while he climbs"
state_items: [S008]
tags: [spiderman1,spiderman2,render,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: psx-spider-man GitHub issue 2, 2026-12-30, Windows, picture of 2560x1440. No version, level or settings given.

Near relatives: 0066 (near walls wave above native scale, fixed in v0.4.0) and Smooth shapes, which bends flat artwork by design and is off
unless turned on.

A second player (GitHub issue 3, v0.4.3, Windows 11) names the same: the world's textures warp, in both games.

**Cause.** psxport drew straight (perspective-correct) textures only on polygons marked for the depth test, and most of the world in both games is
drawn from two sites that are not marked. Those faces kept the console's flat texture walk, which bends a wall's lines along each panel's
diagonal and makes them swim as the camera moves.

**Fix.** psxport 0330: every textured polygon whose corners have depths gets straight textures. Not in v0.4.4; the next release carries it.

Released in v0.5.0 and answered on GitHub issue 2, 2026-12-30.
