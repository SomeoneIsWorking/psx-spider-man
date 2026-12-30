---
id: 63
title: Controls for keyboard and mouse, controller and touch, both games
status: done
state_items: S024
created: 2026-12-24
---

# 0063 — Controls for keyboard and mouse, controller and touch, both games

Both titles' part of psxport `docs/plans/0282-keyboard-and-mouse-play.md`, where the user's decisions are. The page with the reasons:
`docs/controls.md`.

## Built

- `game/runtime/controls.*`: the actions, their keys and buttons, the touch layout, and the stock button setup kept in the games.
- `game/runtime/web_moves.*`: a web move by the d-pad and Web while the stick runs.
- `game/render/prompt_icons.*`: the "select" and "back" prompts of both games show the key or button that is set.
- Touch: five buttons for the right thumb instead of eleven. The four web moves are the stick and Web; Zip and Aim are spares,
  off until the player adds them.

## Seen

2026-12-24, both games unless said: jump, punch, swing and pause by key; web moves by their own key while running (impact webbing and yank
in both, dome in the first, spikes in Enter Electro); at 2400x1080 the touch stick and all the default buttons but Kick, spikes by the stick
and Web (first game), and nothing over the gauges or the compass; the prompts with an Xbox pad and with a keyboard;
Speed Up held, about three times the fields in the same four seconds.

## Not seen

Kick by the new keys and the touch button, L2's action in play, a grab or yank on an enemy, the aimed zip by the new keys, a boss's health bar with touch controls, PlayStation and
Nintendo pictures in the prompts, the spare touch buttons.

## Fewer keys (user, 2026-12-30)

A key or button of its own for every web move is not needed: the moves stay with the stick and Web, as in the games. The separate actions went
from the keys, the controller and the spare touch buttons, and from the trailer's shot list (done 2026-12-30; a saved key for one of them is skipped).
On touch a move gets a button of its own only where it is too hard without one (dash jump in Mega Man X4); web moves are the stick and Web there too.
