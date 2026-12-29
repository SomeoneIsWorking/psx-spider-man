---
id: 67
title: Takes for a trailer of both games
status: done
created: 2026-12-25
---

# 0067 — Takes for a trailer

The Spider-Man part of psxport plan 0294: the takes only. Music, cut, captions and upload are psxport's.

`tools/trailer.py` films every take again with one command (its docstring has the use), through psxport's `tools/port/film.py`. A take starts
from a moment: a warp, the level's opening scene waited out, and the state saved. Two takes that are compared load the same moment, get the
same input at the same picture, and must end with the player in the same place, else they are filmed again.

They show v0.4.0: widescreen with the gauges at its sides, 60 fps (the first game only), the resolution, a web move on a key while he runs,
Options and Controls with a key changed, touch, quick save, speed-up, and quiet scenes for the end card.

Seen (2026-12-25, on the Ally, hidden and silent): all 21 takes at 1920x1080 and 60 pictures a second, each looked at as a contact sheet and
some in single pictures; the takes of each pair ended with the player in the same place. Voices and Enter Electro's music are at 0; the sound
was measured, not listened to.

Left out:

- The helicopter chase (l3a5): dark, and the shots knock him down before the swing.
- Dying: the shade of the game over screen ends at the 4:3 edges (issue 0068). `s1_quick` loads before that screen comes.

The cut is `tools/trailer_shots.json`, the end card `tools/trailer_card.json` (psxport 0294).

The music is the first game's title screen, recorded with psxport `tools/port/game_music.py` (33.6 seconds from its first note to its own end, 100.1 beats a
minute). Public since 2026-12-25: <https://youtu.be/w2QuTQ0jjNc>, Short <https://youtube.com/shorts/rc1XVq_mp2o>.

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.
