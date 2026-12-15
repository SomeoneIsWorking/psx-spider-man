---
id: 52
title: "0 poses blended" at run end is not a pose-blend failure
status: resolved
symptom: the run-end line "Spider-Man 1 poses: 0 drawn blended" in short l1a2_t walks, where an earlier run reported 836
tags: spiderman1,interpolation
created: 2026-12-15
updated: 2026-12-15
---

# 0052 — "0 poses blended" is not a pose-blend failure

Two owners blend poses. `spider1::ObjectMotion` blends every record whose pose is precomputed (flags +0 bit 2,
pose at +0x180); Spider-Man is one (flags 0x486, pose 0x801D2F64 in `l1a2_t`). `spider1::PoseBlend` blends only
the poses `Pose_fetch` 0x80010614 builds during the draw, for articulated records without a precomputed pose.
Its run-end line counted only those, and the short walks from scratch/webzip/l1a2_start.state draw none.

Traced on current code 2026-12-15:
- Warping to `l1a2_t` from play (the level opens with the helicopter flyby) and walking 60 ticks:
  "108 drawn blended, 3 drawn as the later tick" (scratch/webzip/p1).
- Walking right from the start state: Spider-Man's legs and arms take an intermediate pose in every
  in-between (`scratch/webzip/p2/limbs.png`, six consecutive presents); `[motion] objects: 0 of 7296 unpaired`.
- With 60 fps on and off, the player and camera words match exactly after 40 ticks.

Change: the line now names what it counts ("fetched poses (records without a precomputed pose)").
