---
id: 74
title: The camera leaves the round boss arenas, and the outside is black
status: resolved
symptom: in the Carnage fight (l8a5) and in the pit under Mysterio (l7a5), close to the wall, a large part of the picture at the sides is black
tags: spiderman1,camera,widescreen
created: 2026-12-25
updated: 2026-12-30
---

# 0074 — The camera leaves the round boss arenas, and the outside is black

**Cause.** The game's camera goes outside the arena's wall and looks back in. The wall next to it faces away and is hidden, and past the
arena's edge the level has nothing at all. No face is lost: every front-facing face of the unrotated world objects was cast into the picture from RAM dumps of both
scenes, and none covers the black part. The original shows part of it too: in the 4:3 middle 13 % (l8a5) and 29 % (l7a5) of the picture is
empty in the two dumps.

**What it is not.** Faces that cross the near plane are not missing. The game cuts them (issue 0073) or, flag 0x1000, draws them whole. In
142 views of 24 levels of both games no visible face was dropped at the near plane, so cutting more of them would change nothing.

**Fix (2026-12-30, plan 0083).** `Camera_steer` leaves its wall ray out in these fights' camera modes (0x10, 0x11; Enter Electro also 0x12,
0x13). `StickCamera::confine` keeps the eye inside the wall there while the right-stick camera is on, turned by the player or not. With the
option off the camera is the original's. Seen in l8a5 against the wall and in l7a5: no black in either. Against the wall the eye is close
behind him and he is see-through, as everywhere in the game.
