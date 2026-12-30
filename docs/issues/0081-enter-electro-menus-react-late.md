---
id: "0081"
title: "Enter Electro's menus react late"
status: open
symptom: "the second game's menus follow a press later than the first game's"
state_items: [S016]
tags: [spiderman2,input,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: a player's report of 2026-12-30, both games finished on v0.4.3, Windows 11, no log. The same text is psx-spider-man GitHub issue 3.


Measured on 2026-12-30 from press to the row moving: main menu 8 fields in Enter Electro, 9 in the first game (8 with 60 fps off); pause
menu the 4th logic frame (133 ms) in both. So no later than the first game: the time is the games' own chain (pad read, 30 fps menu step,
draw, flip). No cause in the port found; it stays open for a menu this did not cover.

The player's answer (GitHub issue 3): main menu and pause menu, a button or direction takes about 0.7 s to act where 0.3 s is expected. That is far more than
the 8 fields measured here, so it lies between the press and the game or between the picture and the screen on their PC, not in the menu step.
