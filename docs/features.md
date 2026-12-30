# Features — Spider-Man and Spider-Man 2: Enter Electro

Title hops only. Each row is where a title joins a psxport feature hop (`psxport F-X.n`, psxport
`docs/features.md`); a feature with no row runs on the framework alone. Shared rows are `game/`; a
title's own rows name `titles/<title>/`.

## F-BOOT

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-BOOT.1 | `game/product/catalog.cpp:createCatalog` — both identities from each `title.json`, one runtime each |
| 2 | psxport F-BOOT.5 | `titles/spiderman1/runtime.cpp:Runtime::startProgram` — `Crt0Boot`, then points the first turn at retail main `0x8002C354` |
| 3 | psxport F-BOOT.6 | `game/runtime/runtime.cpp:Runtime::registerOverrides` — `StockVSync` at each title's VSync and counter |
| 4 | psxport F-BOOT.6 | `titles/spiderman1/runtime.cpp:Runtime::registerOverrides` — `StockLibgte`, `StockLibcd`, `StockDmaCallbacks`, CdInit, the GPU DMA timeout, `StGetNext` |
| 5 | psxport F-BOOT.6 | `titles/spiderman1/session.cpp:Session` — per-Core `StreamDriver` |
| 6 | psxport F-BOOT.6 | `titles/spiderman2/runtime.cpp:Runtime::registerOverrides` — the `submitFrame` override at `0x8006BE98` |

## F-TURN

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-TURN.2 | `titles/spiderman1/frame_driver.cpp:FrameDriver::stepFrame` — one turn through the injected `ExecuteSlice` to a measured VSync, movie or stream boundary or a spent budget, one field, one fence |
| 2 | psxport F-TURN.2 | `titles/spiderman2/frame_driver.cpp:FrameDriver::stepFrame` — enters crt0 at the admitted entry, then one budgeted turn to a VSync wait, one fence, presented if `submitFrame` ran |
| 3 | psxport F-TURN.4 | `titles/spiderman2/runtime.cpp:Runtime::reportRun` — presented and waited fields |

## F-INPUT

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-INPUT.1 | `game/runtime/runtime.cpp:Runtime::deliverPad` — `StockPadBuffers` at each title's libpad receive buffers |
| 2 | psxport F-INPUT.1 | `game/runtime/controls.cpp:spiderMan1Keys`, `enterElectroKeys`, `touchControls` — the keys, buttons and touch layout |
| 3 | psxport F-INPUT.1 | `game/runtime/web_moves.cpp:WebMoves::playerWeb` — a web move by the d-pad beside the running stick at `Player_web` |
| 4 | psxport F-INPUT.1 | `game/runtime/options_menu.cpp:OptionsMenu` — both OPTIONS rows open the port's menu |
| 5 | psxport F-INPUT.1 | `game/runtime/stick_camera.cpp:StickCamera` — the right stick, the mouse and a drag turn the follow camera |

## F-CD

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-CD.1 | `titles/spiderman1/runtime.cpp:Runtime` — stock `CdRead`, `CdReadSync`, `CD_cw`, `CdSync`, work area `0x800B3B2C`/`30` |
| 2 | psxport F-CD.3 | `titles/spiderman1/runtime.cpp:Runtime::stockCdReadLanded` — overlay code read into heap 1 (`overlayHeapArena`) |

## F-WIDE

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-WIDE.1 | `game/runtime/runtime.cpp:Runtime::guestWidescreenProjection` — the stock aspect policy; Record widens the canvas, the retail centre stays |
| 2 | psxport F-WIDE.2 | missing — Spider-Man 1's outcode pass culls polygons wholly in a margin (issue 0034); Enter Electro unverified (issue 0036) |

## F-SAVE

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-SAVE.4 | `game/runtime/stage_autosave.cpp:savePrompt` — `Save_prompt` (Spider-Man 1 `0x8006F294`, Enter Electro `0x8007A3C4`) as the shell's save steps into a fresh file image, `Card_write` under `CardAutosave::keptWrite` |
| 2 | psxport F-SAVE.4 | `game/runtime/stage_autosave.cpp:costume` — the front end's first `Costume_set` loads the newest copy into the record, so the menu opens on CONTINUE |

## F-DEBUG

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-DEBUG.1 | `game/runtime/debug_menu.cpp:DebugMenu` — `warp <level>`, the catalogue of names from the title's level table (`0x800974A4`; Enter Electro `0x800A3638`) |
| 2 | psxport F-DEBUG.1 | `game/runtime/level_warp.cpp:LevelWarp::apply` — level name and selector 3, the demo flag cleared; Spider-Man 1 from `FUN_8002C174`'s field wait, Enter Electro from `FUN_80031D40`'s frame wait; retail main's level route loads it |
