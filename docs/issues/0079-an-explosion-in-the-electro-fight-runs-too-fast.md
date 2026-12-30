---
id: "0079"
title: "An explosion in the Electro fight runs too fast"
status: resolved
symptom: "at 60 fps an explosion in Enter Electro's last fight looks too fast"
state_items: [S009]
tags: [spiderman2,60fps,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: a player's report of 2026-12-30, both games finished on v0.4.3, Windows 11, no log. The same text is psx-spider-man GitHub issue 3.


The explosion of a destroyed generator (e6m4, `expgrnd` models, update 0x80020798) is not faster: it steps once per 30 fps logic frame, about
20 of them. But only its place was blended: scale and colour, which are all that moves in it, jumped on every second picture.

Fix: `ObjectMotion` also blends a record's scale (+0x24) and colour (+0x20) in the in-betweens, in both games. Seen: the fireball grows and
fades on each of 24 pictures in a row. The console probably dropped frames under this picture and so showed it longer; that is not copied.
