---
id: 65
title: Quick save and load, both games
status: done
state_items: S026
created: 2026-12-24
---

# 0065 — Quick save and load, both games

Both titles' part of psxport `docs/plans/0288-speed-up-and-save-states.md`. Each title's runtime answers when: a save in a level, its pause menu included
(`FrameDriver::inPlay`); a load there and in the front end once the shell is loaded.

Seen 2026-12-24 in both games: save, move, load, play on; the same on the pause menu; load from the menu and Undo; a load from the title after
a fresh start; a save refused in the front end and a load refused while the game boots, each with a notice.
