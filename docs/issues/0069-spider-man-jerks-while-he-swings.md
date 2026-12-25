---
id: 69
title: Spider-Man jerks up and down while he swings and falls at 60 fps
status: investigating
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

## Written 2026-12-25, builds, not measured yet

`DrawReplay::cameraUpdateOverride` puts the later tick's placing words back round `Camera_update` in a replay (`ObjectMotion::place`), and
`ObjectMotion` blends +0x160 of articulated records. The PC restarted before the run.

Next: build, film the swing small and measure his place in every picture (psxport 0294 has the way):
`PSXPORT_SPIDERMAN_DISC=... python3 tools/trailer.py --size 960x540 --out scratch/film/trial s1_wide_169 s1_fps_60 s1_touch`.
Even motion alternates near 0; before the fix the height alternated by 0.9 to 1.1 of the step (30 fps: 0.8). Then the first game's 60 fps takes
are filmed again at full size, the trailer is cut and uploaded again (both versions) and <https://youtu.be/0HR01yblS1Q> is taken down; the fix
needs a release (held until RecompLauncher follows the updater's file names, psxport 0273).
