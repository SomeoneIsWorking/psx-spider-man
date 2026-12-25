---
id: 74
title: A wall that reaches behind the camera leaves a black strip at the side
status: open
symptom: at 16:9, close to a wall, the last stretch of wall and floor at one or both sides is black (l7a5 in the pit under Mysterio, l8a5 beside the left wall)
tags: spiderman1,widescreen,culling
created: 2026-12-25
updated: 2026-12-25
---

# 0074 — A wall that reaches behind the camera leaves a black strip at the side

Seen 2026-12-25 in the scan of every level, with issue 0073 fixed. The strip ends at a wall piece's own edge, not at the 4:3 line: about 48
columns in from the canvas's left edge outside the 4:3 part in `l7a5_t`, and 48 columns inside the 4:3 part in `l8a5_t`, so the original
should show part of it too. Not compared with the original.

**Likely cause, from reading; not traced.** The plain face writer (0x8007C4D8) drops a face when any vertex is nearer than the near plane,
unless its flag 0x1000 is set. Only objects drawn through `ObjectList_draw` get the cut of issue 0073; the world's packed lists (0x80077C08)
never do.

**Next.** Send the dropped faces of the packed lists through `render::FaceClip`. This changes what the original hides: a wall between the
camera and Spider-Man may start to cover him, so it has to be judged in several rooms before it is kept.
