---
id: 39
title: "Enter Electro presents only black when left with no input"
status: resolved
created: 2026-11-03
updated: 2026-12-15
---

> **2026-12-09 (smdemo):** Spider-Man 1's actors-only DEMO is retail behaviour, not a port defect. The port
> (main `f4dcdb9`, hidden, unpaced, sink 3840x2160, ires 0, fps60 1, no input) plays `dem1_t` (level name
> `0x800A568C`, demo flag `0x800B5778` = 1) as a henchman, Spider-Man and the DEMO caption on black. The Beetle
> full-console reference (`psxport/tools/oracle/console.py run`, the same CHD, authentic SCPH-1001 BIOS, no input,
> native) plays `dem1_t` the same way: its 14 captures 150 fields apart from field 6000 show the same henchmen,
> Spider-Man and caption on black, then the menu. `Dem1_L.psx` (12,288 bytes raw) and `Dem1_G.psx` (7,836 bytes)
> are that small on the disc (re-frontier, 2026-08-21), so that level has almost no world geometry to draw.
> Evidence: `scratch/smdemo/port_sm1_attract.png` (port), `beetle_sm1_attract.png` (reference), their logs and
> scripts. Not done: Enter Electro's actors-only DEMO was not yet compared with the reference. If the
> reference draws it on black too, close this issue. If the reference draws its city, trace the port's level
> draw for that DEMO.

> **2026-12-09 (sm2warp):** re-run on main `7654373`, hidden, unpaced, sink 3840x2160, ires 0, fps60 1, Start pressed:
> the Marvel logo, PRESS START title, the Spider-Man logo movie, the main menu, New Game and the level movie all
> present, and New Game reaches `e1m0_t` (`scratch/sm2warp/repro*`, `r1`). Nothing stops after the Marvel logo (still
> showing at field 300, Start pressed there). The actors-only DEMO below stays open.

> **Transcripts 2026-12-05:** the 2026-11-03 sessions landed the black-intro fix (`af4ed2b`, `4d45c91`, both on main); the actors-only DEMO left open on 2026-11-04 was not worked again and the user never mentioned it. Stays open for that DEMO.

# 0039 — Enter Electro presents only black when left with no input

Status: open (2026-11-03): the black intro is fixed; one attract DEMO level draws only its actors. Owner: `titles/spiderman2/` (`spider::enterelectro`).

## Observed
Spider-Man 2 run alone, hidden, unpaced, sink 3840x2160, ires 0, fps60 1, no input, 150 s
(`spiderman_port scratch/assets/spiderman2/SLUS_013.78`, `scratch/picker2/solo2`): 5060 steps, every shot black.
As the focused selector panel (`scratch/picker2/walk`, `right_*.png`) it stays black for 16472 steps (about 9.6e9
guest instructions) while the panel counts as ready. Spider-Man 1 in the same run reaches its menu and a "DEMO"
level.

## Open
Issue 0036 records a Marvel logo once; it is not known whether this is a regression or whether the logo needs input.
The recorded frontier names the likely owner: `external/spider-man-decomp/docs/re-frontier.md` EE-04, the intro STR stream after the logo
waits in `FUN_80093548` for a libstr ring slot that never fills while a CD interrupt (I_STAT&I_MASK 0x004) goes
unclaimed. Not re-traced on HEAD in the 2026-11-03 picker pass; next step is a hang sample of the guest PC in the
selector walk to confirm it is that wait.
Effect on the selector: Enter Electro's panel never shows a picture or its attract demo.

## Cause (traced 2026-11-03, `scratch/picker3/sm2*`)
The intro STR player `FUN_8003035C` spins at `0x8003067C` in `FUN_80030D78` -> `FUN_80093548` for a ring slot in
state 2. Its stream read (Setloc 36:51:32, Setmode 0xE0, ReadS) delivers frame 1's nine sectors into the ring at
`0x8015167C`; on the last one `StCdInterrupt` (`FUN_80091A34`) sets `0x800CE444` = 1 and arms DMA3's interrupt, and
the DMA3 completion callback `0x800986F4` (libapi table `0x800C12B8`, channel 3) is what marks the frame ready and
clears the flag. `spider::enterelectro::Runtime::registerOverrides` bound no `StockDmaCallbacks`, so psxport's
`Hle::irqPoll` read the empty native registry, acknowledged the completion and ran nothing: every later sector was
skipped and the ring never filled.

## Fix
`Runtime` binds `psx::hle::StockDmaCallbacks(0x800C12B8)` (libapi `DMACallback` `0x8009D174`, word for word
SLUS_008.75's `0x8009152C`). The movie then plays, and the title's next screen jumps into an overlay it read to
`0x80150300` through its own libcd, which no code image owned (`ambiguous code-image identity`); `Runtime` now
declares heap 1 `[0x800CF0EC, 0x801FE000)` (bounds at `0x800A8B94`, set by `FUN_800773E8`) as its
`guestCodeModuleWindow`, so the CD transfer into it activates the module residency.

## Proof
`spiderman_port scratch/assets/spiderman2/SLUS_013.78`, build/picker3, hidden, unpaced, sink 3840x2160, ires 0,
fps60 1, no input: `scratch/picker3/sm2l/sheet.png` (15 shots, 10 s apart): the Activision logo, the intro STR
movie, the PRESS START title, the attract DEMO, the title again; 877 presented fields in 8327 steps, clean exit.

## Review fixes (2026-11-03, picker3)
- The heap-1 `guestCodeModuleWindow` took one digest at the first CD transfer into heap 1 (the STR ring at
  `0x8015167C` lies in it) and every later overlay read hit its "already a residency" return, so the image never
  followed an overlay load. Removed. `OverlayLoader` overrides the relocator `FUN_8001EEF0(rel, bin)` that
  `FUN_8001E8E4` calls after reading `NAME.bin` into a heap block of `FUN_8007032C`, and on its return publishes the
  block (`[bin, bin + header >> 4)`, header word at `bin - 4`) as one image with its SHA-256 and a new generation.
  `scratch/picker3/sm2m/run.log`: five loads, 0x80150300..0x80165300 three times with one digest, 0x80151528 and
  0x8017CF40 with their own.
- The intro movie's `[xa:warn] ring overflow ... the SPU is not draining CD audio` (1 to 256 consecutive) had one
  cause: `enterelectro::FrameDriver::stepFrame` never called `spu_audio.frame()`, so the SPU never ran and the
  title was silent throughout while the drive kept pushing XA. Each step now delivers `Timing::takeStepFields()`
  fields (the replaced VSync's, or the field edges a budget-ended turn crossed), commits them and clocks the SPU
  once per field. `sm2n/run.log`: no overflow; `sm2r/cmd.log`: the movie mixes (nonzero 1460..1476 of 737 frames,
  peak 378..5875).
- The screens with Spider-Man alone on black (`sm2l` s04/s09/s12) are the guest's loading screen: the device's own
  VRAM holds only that figure in both buffers (`sm2o/sheet.png` bottom right).
- The libapi DMA callback table moved into the shared `spider::Runtime` for both titles. `scratch/picker3/pw3`
  (picker, hidden, unpaced, sink 3840x2160): Spider-Man 1 reaches its menu and demo, Enter Electro its title, movie
  and DEMO; nine overlay images relocated; the unfocused panel's steps never change (`run.log` `panels:`).

## Left open
One attract DEMO level draws only its actors and the caption (`scratch/picker3/sm2q/black_demo.png`, s12..s14);
the other DEMO levels draw their geometry (`sm2n/sheet.png`, `sm2p/sheet.png`). The device's VRAM for those frames
also lacks the level geometry, so the guest never submits it; the present path is not at fault. Not traced
further: next is the scene list of that level's OT against a level that draws, and the overlay at `0x8017CF40`.

Fourth pass (2026-11-04, `scratch/picker4/ram1`, picker, hidden, unpaced, sink 3840x2160, ires 0, fps60 1):
the actors-only DEMO (`sheet_b.png` b31..b38) runs under the overlay relocated at `0x80151528..0x8015FD28`
(image 3, SHA-256 `8741e105...`, `run.log` 22:17:18); the DEMO levels that draw their city (b52..b69) run under
`0x8017CF40..0x8018B740` (image 5). The black level's record holds 4 to 43 primitive groups, all actors and the
caption. Not traced to a function this pass: next is decompiling the image-3 overlay (dumped from RAM
at `0x80151528` during that DEMO) and reading why its level draw submits no city geometry.
Spider-Man 1 shows the same picture: its first attract DEMO draws Spider-Man and a henchman on black (`scratch/picker4/w1/b_sm1.png`, `ram1/sheet_a.png` a09..a15), so the cause may be shared by both titles' level draw.

## Resolution 2026-12-15
The actors-only DEMO is Enter Electro's `dem1`, and like Spider-Man 1's it has no world on the disc: its script
`dem1_t.trg` loads only `Dem1_L` (9,028 bytes in CD.WAD; `Dem2_L` is 189,340, `e2m1_l` 204,352), `Dem1_O`, `Dem1_G`
(7,848 bytes) and the actors `thug`, `henchman`, `hgoon`, `expgrnd`. The other DEMO levels load their own geometry
and draw their city. Retail behaviour, not a port defect (Spider-Man 1: issue 0041, spider-man-decomp
`docs/notes/attract.md`).
