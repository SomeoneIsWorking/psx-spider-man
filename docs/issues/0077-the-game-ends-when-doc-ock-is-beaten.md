---
id: "0077"
title: "The game ends when Doc Ock is beaten"
status: resolved
symptom: "in the first game's Doc Ock fight (l8a4) the program ends at a hit"
state_items: [S009]
tags: [spiderman1,crash,replay,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: a player's report of 2026-12-30, both games finished on v0.4.3, Windows 11, no log. The same text is psx-spider-man GitHub issue 3.


Reproduced on 2831802 (16:9, 60 fps): the finishing hit ends the process, "Spider pose required a completed guest call, but execution
exited as budget-exhausted". Hits before the last one never did it.

Cause: `Pose_fetch` (0x80010614) unpacks every frame of an animation at a record's first fetch. Ock's fall (animation 0x1F) takes more than
one field, and the `PoseBlend::fetch` override allowed its nested call one field, then aborted. The override is installed whatever the 60 fps
setting is; it came with 3e6aedf (plan 0070) and is shared by both games.

Fix: the call goes on over as many fields as it needs (`callOriginalResumingToReturn`), and so does the replay's camera update. Seen: the
same hit plays the fall, the field goes down and the next movie starts; that call took 5 fields.
