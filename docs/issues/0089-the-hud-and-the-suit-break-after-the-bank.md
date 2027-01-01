---
id: "0089"
title: "The HUD and Spider-Man's suit are drawn wrong in the level after the bank"
status: open
symptom: "Spider-Man 1 plays well through the bank; in the next level the HUD and Spider-Man's suit are wrong"
state_items: [S022]
tags: [spiderman1,texture,hud]
created: 2027-01-01
updated: 2027-01-01
---

RecompLauncher 249828 (v0.4.2, Windows 11 package, USA disc, 2027-01-01), with a log and no picture. The same player sees scenery
textures straighten and bend as Spider-Man comes near, which is 0085, fixed after v0.4.2.

**What the log says.** One sitting from New Game: `l1a1_t`, `L1A2_T`, `L1A3_T`, `L1A4_T`, then `L2A1_T` at 00:35:18, 43 minutes in.
The stage boundary's autosave is written there. `L2A1_T` is then loaded twice more within two minutes, and the player leaves it for
`l9a1_t` and quits. No error is logged at the change of level.

**Not known.** Whether v0.5.3 still does it: nothing in `game/runtime/stage_autosave.*` has changed since v0.4.2. 0047 had a wrong suit
in Enter Electro from the same autosave, by way of Continue; that it is the same cause here is a guess.

**To reproduce.** `L1A4_T` to `L2A1_T` in one run with the autosave on, then a load of `L2A1_T` again; compare the HUD's and the
suit's texture rects and CLUT rows with a run that starts in `L2A1_T`.
