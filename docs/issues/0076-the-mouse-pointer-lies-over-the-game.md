---
id: "0076"
title: "The mouse pointer lies over the game"
status: investigating
symptom: "the pointer shows during play and moves with the slightest touch of the mouse"
state_items: []
tags: [input,mouse,user-report]
created: 2026-12-29
updated: 2026-12-29
---

GitHub issue 1. No title hid the pointer except while the mouse turned a camera.

Fix, in psxport for every title: `Pad::followMouseLook` shows the pointer only while the port's menu is open (`RenderWindow::followPointer`).
Resolved with the release that carries it; the look at a shown window is still to come.
