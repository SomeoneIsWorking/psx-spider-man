---
id: "0082"
title: "Enter Electro holds a still picture at every level change"
status: resolved
symptom: "the second game loads slower than the first"
state_items: [S020]
tags: [spiderman2,loading,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: a player's report of 2026-12-30, both games finished on v0.4.3, Windows 11, no log. The same text is psx-spider-man GitHub issue 3.


Cause: a level change freezes the picture in grey and counts down `Cover_hold` (0x800C2430) while nothing loads. The port removed that wait in
the first game only.

Fix: `LoadCover` is shared (`game/runtime/`) and Enter Electro has its layout (`PSXPORT_SPIDER2_LOAD_REMOVAL`, on by default). Seen, e1m2 to
e1m3: 30 still grey and 60 black pictures before, none now; levels and demos follow each other as before.
