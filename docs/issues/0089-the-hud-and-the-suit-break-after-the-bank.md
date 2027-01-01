---
id: "0089"
title: "The HUD and Spider-Man's suit change in the level after the bank: most likely the Spider-Armor"
status: open
symptom: "Spider-Man 1 plays well through the bank; in the next level the HUD and Spider-Man's suit are wrong"
state_items: [S022]
tags: [spiderman1,texture,hud,user-report]
created: 2027-01-01
updated: 2027-01-01
---

RecompLauncher 249828 (v0.4.2, Windows 11 package, USA disc, 2027-01-01), with a log and no picture. The same player sees scenery
textures straighten and bend as Spider-Man comes near, which is 0085, fixed after v0.4.2.

**No drawing fault found (2027-01-01).** The likely cause is the game's own Spider-Armor. The last bank level, `L1A4_T`, has one
(node 349 of its `.trg`). It turns the suit white and the HUD's face and health bar blue, and the game record carries it into the next level
(decomp `docs/notes/hud.md`, "The Spider-Armor"). So `L2A1_T` opens with another suit and another HUD, as on the console. That this player had
taken it is not proven: the log did not say.

**What ran**, hidden, 16:9, 60 fps:

- HEAD, `l1a2_t`, `l1a3_t`, `l1a4_t`, `l2a1_t` in one run with the autosave, then `l2a1_t` again; and straight to `l2a1_t`. HUD and suit right in
  both, and the suit's 13 texture rects and 13 CLUT rows (list 0x80099A18) equal.
- HEAD and the released v0.4.2 (Linux), the armour put on in `L1A4_T` through the pickup's own call, then the level script's exit to `L2A1_T`: white suit
  and blue HUD, whole, the same rects and CLUT rows in both versions. Taken off in `L2A1_T`, every rect and row equals the run without it.

**Not tried:** the levels played to their end by hand, the pickup taken where it lies, and Windows with the player's GTX 970.

**Ruled out.** `StageAutosave`: the save at this boundary was written in every run above. The level exit's tint works on the frame buffer
only, no palette.

**Since then** the `[load]` line of the log names the suit and the armour carried (`suit 0 armour 1`), so the next log tells the two apart. In a
run it says 1 from `L2A1_T` on, and still after quitting to the title and choosing Continue: this player quit and continued twice.

**Asked 2027-01-01** on the report, in Portuguese: how the suit and HUD looked (white and blue?), a picture if it was anything else, and whether v0.5.3
still does it. The reply also says the bending textures are fixed since v0.4.2.

**Left:** the player's answer or a picture. A white suit with a blue HUD is the armour; anything else reopens the search.
