---
id: "0085"
title: "The world bends at higher resolutions"
status: resolved
symptom: "with the resolution turned up the world looks bendy: the floor shifts as Spider-Man moves, buildings look odd, windows curve while he climbs"
state_items: [S008]
tags: [spiderman1,spiderman2,render,user-report]
created: 2026-12-30
updated: 2026-12-31
---

Source: psx-spider-man GitHub issue 2, 2026-12-30, Windows, picture of 2560x1440. No version, level or settings given.

Near relatives: 0066 (near walls wave above native scale, fixed in v0.4.0) and Smooth shapes, which bends flat artwork by design and is off
unless turned on.

A second player (GitHub issue 3, v0.4.3, Windows 11) names the same: the world's textures warp, in both games.

**Cause.** psxport drew straight (perspective-correct) textures only on polygons marked for the depth test, and most of the world in both games is
drawn from two sites that are not marked. Those faces kept the console's flat texture walk, which bends a wall's lines along each panel's
diagonal and makes them swim as the camera moves.

**Fix.** psxport 0330: every textured polygon whose corners have depths gets straight textures. Not in v0.4.4; released in v0.5.2, 2026-12-31, answered on issue 3.

Released in v0.5.0 and answered on GitHub issue 2, 2026-12-30.

**Second cause (GitHub issue 3 again, v0.5.0, confirmed by the user 2026-12-30).** Walls next to the camera still had curved brick lines. A
face with a corner nearer than 0x8B is cut at the picture's edges and drawn in 4 by 4 pieces by a writer that divides by hand, not with the GTE,
so its pieces reached the renderer without depths and in whole pixels (Spider-Man `l2a1`, about a tenth of the picture).

**Fix.** `render::FaceClip` cuts in full precision and writes the pieces itself, each corner with its exact place, depth and texel. The guest's
writers of the pieces (Spider-Man 0x80079334, Enter Electro 0x80085974) are no longer called.

**Third cause (GitHub issue 2 again, v0.5.0).** Whole panels beside the camera still bent as it turned: a corner more than 1024 pixels off the
picture was kept at the console's screen limit, and the split grid rebuilt the wall from it. psxport 0332 keeps and draws it where it lies.

**Loose pieces that flash (same report: "some flickering in the background").** Retail cuts near faces only in some levels ([0x800B58C0],
Enter Electro [0x800C2A20]) and there only the ones flagged 0x80; any other face with a corner nearer than 0x8B was dropped, or drawn with that
corner out of place, for a frame or two (`l2a2` ceiling while swinging). `ViewPublish` turns the cut on in every level and `render::FaceClip`
cuts every face that comes that near. The report names no place, so whether this is the flicker its writer saw is not known.

Left as retail: in `l2a2` the game itself hides the recess above the ceiling and shows it a few frames after the camera has passed (object flag 0x1).

Released in v0.5.1, 2026-12-30, with a correction on GitHub issues 2 and 3. Whether the flashing pieces are the "flickering in the background" of issue 2 is not known: the reporter was asked for the level or a marked spot.

**Third cause (GitHub issue 3, v0.5.1, 2026-12-31).** The skies: colour bands with no texture, blended flat across the screen and kinked where
their polygons meet. Fixed in psxport 0334; released in v0.5.2, 2026-12-31, answered on issue 3.
