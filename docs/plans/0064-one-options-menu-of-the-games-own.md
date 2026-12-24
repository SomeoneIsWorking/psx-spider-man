---
id: 64
title: One OPTIONS menu, drawn like the games, both games
status: done
state_items: S025
created: 2026-12-24
---

# 0064 — One OPTIONS menu, drawn like the games, both games

Both titles' part of psxport `docs/plans/0281-the-games-options-hold-the-pc-options.md`.

## Built

- `game/runtime/options_menu.*`: OPTIONS of the title menu opens the port's menu instead of the game's page, and the pause menu, which had
  no such row, has one. The game's own OPTIONS row stays chosen when the menu closes.
- `assets/menu/`: the menu's look, one page for both games with a picture of its own each. Art of our own (`tools/art/menu_art.py`), nothing
  from a disc. The font is Archivo Italic (SIL OFL, `Archivo-OFL.txt`), cut to 0x20-0x17F and the arrow U+2192.
- `game/runtime/sound_settings.*`: the games' sound levels as rows: effects (with the music in the first game), music (Enter Electro), voices,
  movies, and stereo or mono. A row left at Default leaves the game's own level, and a loaded save's, alone.

## Left out

| the games' row | why |
|---|---|
| SCREEN ADJUST | moves the picture on a television |
| Vibration | the port drives no motor |
| Controller setups | the Controls page changes every button; the games stay on the stock setup |
| WEB CONTROLS, KID MODE CONTROLS | help pages; the Controls page names the actions |

## Seen

2026-12-24, 1920x1080: every page in both games (More and About in the first only); OPTIONS from the title menu and the pause menu, back to the
same row, in both; the game stands still while the menu is open in play; the levels reach the game's own words. Not seen: a level taken up
from a real save.
