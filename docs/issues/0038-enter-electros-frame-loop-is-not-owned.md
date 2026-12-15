---
id: 38
title: "Enter Electro's frame loop is not owned"
status: resolved
created: 2026-10-28
updated: 2026-12-16
---

> **Transcripts 2026-12-05:** nothing after 2026-11-15; no user word and no owned Enter Electro loop on main. Stays open.

# 0038 — Enter Electro's frame loop is not owned

Status: open (2026-10-28, Spider-Man 1 owned 2026-11-15). Owner: `titles/spiderman2/frame_driver.cpp`.

## What the code does
Enter Electro runs main `0x80031F54` as guest turns; each turn ends at a libetc VSync (`0x80091604`) or a spent budget and delivers `Timing::takeStepFields()` (the replaced wait's fields, or the edges a budget-ended turn crossed) and clocks the SPU once per field (issue 0039).

## Why it matters
The workspace rule (psxport `docs/workspace/WORKSPACE.md`, "Each title owns its frame loop") wants the frame driver to run the guest's per-frame update and draw and decide the cadence, replacing the guest's VSync waits. Until then the loop is on the fallback.

## What blocks it
The per-frame update and draw are not identified inside main, and nothing past the Marvel logo presents (EE-04). Next: decompile the main loop and own it the way `spider1::FrameDriver` owns `GameLoop_run`.

## Resolution (2026-12-16)
The gameplay loop `FUN_80031D40` is Spider-Man 1's `GameLoop_run`: `Field_spin(1)` at `0x80031E6C` is its idle wait, run only when no field passed during the update and draw, and `Field_spin(1)` at `0x80031E8C`, before DrawSync(1) and submitFrame, is its frame wait. `FrameDriver::spinFields` replaces `Field_spin` `0x80069154`: the idle wait returns, the frame wait is a two-field wait counted from the last frame's (`max(2, K + 1)` fields), and every other caller (the level-exit grey `FUN_8006B058`, loaders) waits its n edges from the call (`Timing::noteFieldSpin`). Calling the original spin for those instead restarted it at its entry after each budget-ended turn and never returned. From a saved `e2m1_t` state, 600 turns presented 595 frames over 1,201 fields (30 fps); a warp to `e3m1_t` reached gameplay through the level route, and a cold boot reached PRESS START.
