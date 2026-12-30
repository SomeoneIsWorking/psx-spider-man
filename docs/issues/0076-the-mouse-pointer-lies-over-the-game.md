---
id: "0076"
title: "The mouse pointer lies over the game"
status: investigating
symptom: "the pointer shows during play and moves with the slightest touch of the mouse"
state_items: []
tags: [input,mouse,user-report]
created: 2026-12-29
updated: 2026-12-30
---

GitHub issue 1. No title hid the pointer except while the mouse turned a camera.

Fix, in psxport for every title: `Pad::followMouseLook` shows the pointer only while the port's menu is open (`RenderWindow::followPointer`).
Released in v0.4.4 and answered on GitHub (2026-12-30), where the player is asked to say if it still shows. Read in the code only: nobody has
looked at a shown window yet, so this stays open until then.
