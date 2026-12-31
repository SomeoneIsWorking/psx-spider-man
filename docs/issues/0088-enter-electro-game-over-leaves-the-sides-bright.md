---
id: "0088"
title: "The game over shade leaves the sides bright at 16:9"
status: resolved
symptom: "on Enter Electro's game over screen the picture is dark in the middle and bright in a strip at each side"
state_items: [S008, S016]
tags: [spiderman1,spiderman2,widescreen]
created: 2026-12-31
updated: 2026-12-31
---

Found by psxport's picture warnings (psxport 0333) run on `e1m1_t`.

**What draws it (found by running it, 2026-12-31).** Not the fade quad (`0x8001DF90`): widening that changed nothing. `Screen_exitTint`
(`0x8006B058`) copies the picture, darkens it row by row with `StoreImage`/`LoadImage` (psxport records these as `present::Recolour` rows of 512)
and lays flat quads over it; the game over screen (`0x80017940`) then shows that copy.

**Where it stops.** When the rows are applied the canvas's margins are 0 on both sides while its reach is 172 columns, so only the 512 retail
columns are darkened.

**Cause and fix.** The tint runs over frames the game never shows, and psxport kept those records without their margins (psxport 0336).
With that fixed the whole 16:9 picture is darkened (seen 2026-12-31). The release after v0.5.2 carries it.
