---
id: 35
title: "At 16:9 the level-exit tint covers only the 4:3 picture"
status: fixed
symptom: attract demo at 16:9, frame 14000, a translucent darkening covers x 86..597 and the margins stay bright, with visible edges at both joins
state_items: S008, S016
tags: spiderman1,widescreen,2d,record
created: 2026-10-15
updated: 2026-12-16
---

> **2026-12-16, fixed: the exit tint covers the whole canvas.** `render::ExitTint` (`game/render/exit_tint.*`, installed
> by `ScreenWidening` from each title's `ScreenLayout`) takes `StoreImage` and `LoadImage` (SM1 0x80081CB0/0x80081C50,
> EE 0x8008E354/0x8008E2F4) only when they return into `Screen_exitTint`'s row loop: each row read becomes a
> `present::Recolour` of that row with the game's map (red and green weights 0x2AA, blue 0x555, shift 12, the same
> values as `* 0x155 >> 11` and `* 0x555 >> 12`), and the row write is dropped. psxport's record draws the recolour in
> place on the GPU at scale, over the margins too (psxport `docs/presentation.md` Recolour). Shown in hidden runs
> (ires 0, fps60, 3840x2160 sink), paused and stepped from a state: Spider-Man 1 `l1a2_start.state` + `warp l2a1_t`,
> Enter Electro `e2m1.state` + `warp e3m1_t`. At 16:9 every lit sample of both margins and the centre lies on the
> tint's colour line (r = g, b about 2r), the centre's mean equals the 4:3 run's (SM1 [48, 48, 100], EE [19, 19, 43]),
> the centre keeps full detail, and two 16:9 runs per title are pixel-identical
> (`scratch/exittint/sheet_sm1b.png`, `sheet_eea.png`, `sm1_join_crop.png`). The guest's CPU loop still recolours its
> unread row buffer; it is never written anywhere.

> **2026-12-16, the iris is fixed; the darkening is the exit tint.** `render::IrisWipe` (`game/render/iris_wipe.cpp`,
> installed by `ScreenWidening` from each title's `ScreenLayout.irisDraw`/`irisRadius`) moves the iris's left and right
> panels' outer edges to -margin and 512+margin after `Iris_draw` links them. Shown in Spider-Man 1's attract at 16:9: the
> demo's opening iris is black to both canvas edges (`scratch/iris/iris_open.png`). No read-back stall in four runs (two
> warps from `l1a2_start.state` to `l2a1_t` through the exit tint, two attract runs over 5,000 frames); the stall the
> `smws` lane saw does not reproduce on HEAD.
> The darkening this issue reports is not the iris. It is `Screen_exitTint` (SM1 0x800604CC, EE 0x8006B058;
> spider-man-decomp `docs/notes/frame-loop.md`): 240 `StoreImage` rows of the drawn buffer, each pixel rewritten on the
> CPU as blue-grey, `LoadImage`d back. The uploads replace the centre with the native-resolution tinted picture and
> the margins, which exist only in the record canvas, keep the untinted scene at full detail
> (`scratch/iris/a/i4_crop.png`). Widening it needs psxport to recolour a displayed canvas in place at scale, margins
> included (the per-pixel map is linear: red and green `sum * 0x155 >> 11`, blue `sum * 0x555 >> 12`), with
> `Screen_exitTint` owned natively to request it; `present::ReadBackTexture` covers a read-back loaded as a texture
> page, not one written back over the displayed buffer.

> **2026-12-10, Enter Electro.** The same iris is at `0x8006B888`: the same four panels with x 0..256-r and 512..256+r, and the same
> radius test against 0x1000. A fix at the panels' owner serves both titles through one `ScreenLayout` entry.

> **2026-12-10, traced, not fixed.** The darkening at demo end is most likely the level-transition iris
> `0x80060CF8` (called from `0x80060C64` in `Render_walk`): while its radius [gp+0xCA0] is below 0x100 it links four
> black F4 panels round the hole, 0x18 bytes each from the packet cursor: left x 0..256-r, right 512..256+r, top and
> bottom between them; then the spider emblem's polygons from the shape table 0x800A4C14/0x800A4CF4. The left and right
> panels stop at x 0 and 512, so the margins stay open while the iris closes. A native wrapper that moved those two
> outer edges to -margin and 512+margin was tried (lane `smws`; the code is in `scratch/smws/wip/iris_wipe.*`): three runs that
> passed a demo end or a warp from the demo then stopped on the watchdog inside `RecordRasterizer::readNative`'s
> download (guest StoreImage at 0x80083264 from 0x80083158), and none without it. That read-back of a record whose
> drawn margins are full is a psxport defect to find before the panels can widen; it was not landed. The pause screen
> (`0x8006A6F0` greys every OT polygon, `0x8006A21C` draws the emblem from the same shape table, centred on x 256) is
> a 4:3-authored design and shows the greyed scene in the margins, as intended for a centred 2D layer.

> **Transcripts 2026-12-05:** nothing after filing on 2026-10-15; no user word and no fix. Stays open.

Reproduce: `spiderman_port` headless with `aspect=1`, `pick spiderman1`, shot at frame 14000
(`scratch/restructure/smoke/sm1-169-attract/f14000.png`). The darkened span is exactly the
4:3 picture, so the quad is authored to the 512-wide retail screen and Record places it there.

Not yet traced: which guest function emits the quad and whether it is the transition wipe
(the deleted `Spider1TransitionWipe` named one retail wipe). Next: watch
the GP0 record at frame 14000 for a 512-wide semi-transparent primitive, decompile its emitter, and widen the
quad there (x -86, w 684) under the title's aspect policy.

> **2026-12-22.** While the iris opened from radius 0x100 on, the margins were open round its ring: the game links no
> panels then. `IrisWipe` adds two from the ring's outer edge until it has passed the canvas edges. Shown in Spider-Man at
> a level start.
