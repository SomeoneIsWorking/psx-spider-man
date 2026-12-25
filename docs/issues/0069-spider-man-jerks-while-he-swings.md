---
id: 69
title: Spider-Man jerks up and down while he swings and falls at 60 fps
status: resolved
symptom: at 60 fps Spider-Man himself shakes while the scene moves smoothly, seen in the trailer
state_items: S009
tags: interpolation,camera
created: 2026-12-25
updated: 2026-12-25
---

# 0069 — Spider-Man jerks while he swings

User report, 2026-12-25, on the published trailer. The first game only; Enter Electro is not interpolated.

## Measured

Spider-Man's place on the screen in every picture of the takes (`s1_wide_169`, `s1_touch`, `s1_fps_60`; 960x540): his height
steps -9.1, +0.7, -9.2, +0.5 where the 30 fps take steps -8.0, -8.3, so an in-between shows him a whole step on and the next real
picture takes it back.

## Causes, by the code

- **The camera is halved twice.** `Camera_update` runs inside `Render_walk`. In an in-between it follows the objects already
  moved halfway, and `CameraBlend` then moves its result halfway again, so the view goes a quarter of the way while Spider-Man goes half.
- **His turn is not blended.** An articulated record is turned by the rotation MATRIX at +0x160, which its update leaves;
  `ObjectMotion` blended only the angles at +0x10, which `Model_drawArticulated` does not read.

## Fix (ad362ba)

`DrawReplay::cameraUpdateOverride` puts the later tick's placing words back round `Camera_update` in a replay (`ObjectMotion::place`), so
the camera is blended once; `ObjectMotion` blends +0x160 of articulated records.

Measured 2026-12-25 on the same takes at 960x540: the alternation of his height fell from 0.91 to 0.20 of the step (`s1_wide_169`), 0.42
to 0.16 (`s1_fps_60`) and 1.08 to 0.22 (`s1_touch`). Followed as a box, his steps in the jump and the fall come in near-equal pairs
(-10.9, -10.4, -9.4, -7.6; 3.1, 3.1, 3.0, 3.6). Sixteen pictures of the jump were looked at.

Players get it with the next release (held until RecompLauncher follows the updater's file names, psxport 0273). The trailer that showed the
fault was deleted; the next one waits for plan 0070.
