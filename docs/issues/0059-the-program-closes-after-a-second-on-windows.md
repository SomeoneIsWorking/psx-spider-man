---
id: "0059"
title: The program closes after a second on Windows
status: investigating
symptom: v0.2.0 on Windows 10 opens a terminal window that closes after a second, also with the disc beside it or dropped onto it
state_items: []
tags: [windows, release]
created: 2026-12-22
updated: 2026-12-22
---

A player reported it on Quiver on 2026-12-14, for v0.2.0.

The likely cause is psxport 0232: on Windows the setup screen found no font, and with no disc set up yet the program then
ended without a message. That is fixed in v0.2.1. A Spyro player with the same symptom says it works now; the Spider-Man
player has not confirmed it. Dropping the disc onto the program was not supported in v0.2.0 or v0.2.1 and is from the next
release on (psxport 0251).

The next release also shows a message whenever a start fails (psxport 0260), so a different cause would name itself.
