---
id: 51
title: Start after idling on the title screen aborts in View_publish
status: resolved
symptom: after about two minutes on PRESS START, pressing Start aborts with "Spider View_publish required a completed guest call, but execution exited as budget-exhausted at 0x8007AC74"
tags: spiderman1,spiderman2,render,execution
created: 2026-12-15
updated: 2026-12-15
---

# 0051 — Start after idling on the title screen aborts in View_publish

Found while reaching the web zip wall (2026-12-15): first seen with a level warp armed, then reproduced without
one. Boot, wait 160 s on PRESS START, tap Start: abort 60 ms later (scratch/webzip/w3). Start after 40 s does not
abort (w1).

## Cause
`View_publish` (native in `render::ViewPublish`) ends with the colour-cycle calls `FUN_8007ABDC(list)` and
`FUN_8007A764`. `FUN_8007ABDC` advances each cycle by the fields since its last run
(`[gp+0x1160] - [gp+0x10EC]`), walking its key frames one at a time, so its length grows with the time a
screen spent without it. After the title idles, the first gameplay frame's call runs past one field. The
override called it with `callGuestNow`, which requires the call to return within one turn, and aborted.

## Fix
`ScreenLayout::ObjectDraw` carries each call's guest return address (the jal sites in `View_publish`,
0x80076230.. in Spider-Man 1, 0x8008282C.. in Enter Electro) and the override runs them with
`callGuestToReturnResuming`, uncapped: the catch-up bounds the call, and the overrun frame ends on the field the
guest clock reached.
