---
id: "0059"
title: The program closes after a second on Windows
status: resolved
symptom: v0.2.0 on Windows 10 opens a terminal window that closes after a second, also with the disc beside it or dropped onto it
state_items: []
tags: [windows, release]
created: 2026-12-22
updated: 2026-12-25
---

> **2026-12-25, resolved in v0.2.1.** The cause is psxport 0232, from reading: v0.2.0's setup screen looked for its font in Linux,
> Android and macOS folders only, so on Windows it could not open and the program ended; a Spyro player had the same with that
> version. The crash of psxport 0304 (going back to the selector) is not this: it needs a game to have been played, and the live selector
> came after v0.2.0. The player has not confirmed; a new report with a current version would be a new issue.

A player reported it on Quiver on 2026-12-14, for v0.2.0.

The likely cause is psxport 0232: on Windows the setup screen found no font, and with no disc set up yet the program then
ended without a message. That is fixed in v0.2.1. A Spyro player with the same symptom says it works now; the Spider-Man
player has not confirmed it. Dropping the disc onto the program was not supported in v0.2.0 or v0.2.1 and is from the next
release on (psxport 0251).

The next release also shows a message whenever a start fails (psxport 0260), so a different cause would name itself.

A second cause is known: the frame watchdog ended a run that showed no new picture for 3 seconds. The released v0.2.1
Windows file stopped that way under Wine on a loaded PC, and with `PSXPORT_WATCHDOG=30` the same file ran on into the
first level. psxport 0263 makes it 30 seconds in a shown window, from the next release on.

Neither is shown to be this player's cause: his program closed after one second, on v0.2.0. Open until he confirms.
