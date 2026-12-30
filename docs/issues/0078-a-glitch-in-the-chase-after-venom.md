---
id: "0078"
title: "A glitch in the chase after Venom"
status: open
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
