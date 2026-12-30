---
id: "0080"
title: "World pieces and objects go missing at 16:9"
status: open
symptom: "now and then the world's geometry is wrong, and objects vanish at the picture's sides in widescreen"
state_items: [S008, S016]
tags: [spiderman1,spiderman2,widescreen,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: a player's report of 2026-12-30, both games finished on v0.4.3, Windows 11, no log. The same text is psx-spider-man GitHub issue 3.


Not found on 2026-12-30 at 16:9, 60 fps. Looked at, turning and walking in most: l1a1, l2a1, l3a1, l3a4, l5a1, l5a3, l6a1, l7a3, l8a1, l8a4 and
e1m1, e2m1, e3m0, e4m1, e5m1, e6m3, e6m4. World and objects reach both edges; in a 48-picture turn in e1m1 a gunman, lamps, bins and
rubble leave and enter at the picture's edge, none at the 4:3 lines. The earlier causes were 0066 and 0073, both fixed before v0.4.3; the
black outside of the round arenas is 0074. Needed: a level, or a picture.

The same player on 2026-12-30 (GitHub issue 3): the geometry fault they mean is the world's textures warping, in both games. That is 0085.
