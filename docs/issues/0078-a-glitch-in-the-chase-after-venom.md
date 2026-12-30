---
id: "0078"
title: "A glitch in the chase after Venom"
status: resolved
symptom: "something goes wrong at 60 fps in the first game's chase after Venom (l5a1); the report does not say what"
state_items: [S009]
tags: [spiderman1,60fps,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: a player's report of 2026-12-30, both games finished on v0.4.3, Windows 11, no log. The same text is psx-spider-man GitHub issue 3.


Not found on 2026-12-30. From one saved state, main RAM after 60 logic frames is byte-identical with 60 fps on and off, so the chase itself
runs the same. In 400 pictures of a played chase (run, jump, swing, climb, Venom close by) every in-between lies between its neighbours, and
Venom waits and goes on as the player follows. Needed: what is seen, and where in the chase.

The player's answer (GitHub issue 3, 2026-12-30): when Venom leaves the building, Spider-Man does not come out after him; he turns to his right,
gets on the wall inside the building and crawls up. So it is a scripted move that goes wrong, not a picture. The level's opening scenes
(`l5a1_t`) play right; the place where Venom goes through a building is later in the chase.

The place: node 70 of `l5a1_t`, started by the flat mesh in the broken window at (18200, 0, 4510) (spider-man-decomp docs/notes/level-scripts.md).

Cause: two clocks. A chain of 38 script timers ends by giving the camera back behind him; a list of its own runs him to the right, by the
camera, and jumps him out of the window. Each timer runs over by one tick, so the chain is longer the longer the frames are. On a console emulator a
sixth of the scene's frames last three fields and the camera comes back 4 fields after the jump. The port's frames always last two: it came back
40 fields before the jump, "right" became the side wall, and he clung to it and crawled up. 60 fps has no part in it: the logic runs the same with it off.

Fix: `spider1::LevelTimers` gives each such timer one tick more while a script plays the player. The camera now comes back 32 fields after the jump.
Seen from one saved state at 16:9 and 60 fps: before, he clings inside; after, he leaves through the window and swings to the building
across the street; with 60 fps and widescreen off he leaves too. Longer frames by the scene's cost were tried first and dropped: 4:3 passed, 16:9 missed by 12 fields.

Also: the aimed web zip, the web moves and the right stick no longer act while a script plays the player (both games). Read from the code, not
the cause here.

Released in v0.5.0 and answered on GitHub issue 3, 2026-12-30.
