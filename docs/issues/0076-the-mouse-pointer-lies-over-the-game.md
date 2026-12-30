---
id: "0076"
title: "The mouse pointer lies over the game"
status: resolved
symptom: "the pointer shows during play and moves with the slightest touch of the mouse"
state_items: []
tags: [input,mouse,user-report]
created: 2026-12-29
updated: 2026-12-30
---

GitHub issue 1. No title hid the pointer except while the mouse turned a camera.

Fix, in psxport for every title: `Pad::followMouseLook` shows the pointer only while the port's menu is open (`RenderWindow::followPointer`).
Released in v0.4.4. The player who reported it confirms on GitHub (2026-12-30) that the pointer stays away during play and shows only in the menus.
