# Project state — spider1

`partial` = some subset demonstrated; `missing` = nothing product-facing exists; `blocked` = the
predecessor is missing; `verified` = the observable condition holds. Which reverse-engineering steps
are ground-truth-ready and which are not lives in the decomp, `external/spider-man-decomp/docs/re-frontier.md`.
The decomp is [spider-man-decomp](https://github.com/SomeoneIsWorking/spider-man-decomp) (ours, MIT): splat
configs for both executables, the symbol map and the RE notes; plan 0001 moves the port's addresses onto it.

| id | capability | state | evidence / gap |
|---|---|---|---|
| S001 | Launcher selects and authenticates one title, provisions its executable, launches the product | verified | `tools/run.py`; both serials plus missing/unknown/ambiguous/mismatched inputs |
| S002 | Spider-Man reaches both intro movies and early `dem1` under its native owners | partial | Lightrec run plays the three retail logo movies (425 STR fields: ATVILOGO, LOGO, TTSLOGO) through the guest's own CD interrupt service and DMA3 frame callback, then the overlay loader's CdRead landings publish as images (issue 0031), the legal screen, the main menu and an attract demo (3D, "DEMO" caption) present at both aspects; the first attract demo is `dem1` (its six files `dem1.sfx/.vab/_g/_l/_o/_t` are read, issue 0025); the loop then plays `dem3` |
| S003 | Enter Electro executes through its measured crt0 and first game-owned-call boundary | partial | `SLUS_013.78` authenticated; `enterelectro::FrameDriver` runs crt0, main `0x80031F54` and the Marvel logo with one fence per step (600/600 at the cap); the intro STR stream waits forever for its first sector (EE-04) |
| S004 | Spider-Man platform services owned through measured native seams | partial | psxport's `StockLibgte` (SetGeomOffset/SetGeomScreen), `StockLibcd` (CdRead/CdReadSync/CD_cw/CdSync), `StockVSync` and `StockDmaCallbacks` bound in `spider1::Runtime::registerOverrides`, CdInit and the GPU DMA timeout as title overrides; retail CD command wait and full callback equivalence unverified |
| S005 | Render seam owns frame policy and a native frame envelope | partial | the owners in `spider::render` compile as `spider_render_contracts` and no product links them yet — an image-aware title render boundary is required |
| S006 | Named scenes have complete native display-list producers | missing | no scene has a producer |
| S007 | Animated mesh input, pose identity, and pre-GTE composition contracts | partial | `mesh_animated_vertex.*`, `mesh_pose_contract.*` decode and are unit-tested; no live corpus run has produced valid pose rows |
| S008 | Title-correct widescreen projection from active game state | partial | Record path with the stock aspect policy; the 684x240 canvas keeps the retail centre 256. The menu is the 4:3 picture at x 86 with black margins and the attract demo and its "DEMO" caption sit at their 4:3 place, not stretched or slid. Gaps: polygons wholly inside a margin are culled by the outcode pass `FUN_8007C2AC` (issue 0034); full-screen shade quads cover only the 4:3 picture (issue 0035) |
| S009 | True per-object interpolated 60 fps | partial | Spider-Man 1 gameplay: the owned loop runs at two fields per logic frame and the replay of `Render_walk` draws each in-between with the camera, objects and poses blended; after `warp l1a2_t` the running player's in-betweens sit between their neighbours, and a paced run shows 0.50 logic tick per 60 Hz vblank on 2033 of 4575 vblanks with 0 refused replays. Front end, movies and Enter Electro are not interpolated |
| S010 | No whole-frame compatibility fallback on the shipping path | verified | the retired whole-guest-frame owner, its selector and its tests are absent; no tool guards against their return since `tools/source_policy.py` was deleted |
| S011 | The product builds with Clang on Linux x86-64 | partial | `tools/port/consumer_build.py` configures and builds `spiderman_port`; no release host is qualified |
| S012 | Input, memory card, and runtime module placement support gameplay | partial | pad receive-buffer layout proven by `spiderman1_runtime`; after `warp l1a2_t` a held Up runs Spider-Man forward on the rooftop (`scratch/restructure/smoke/sm1-warp-play/`); memory card and module placement not qualified |
| S013 | FMV and audio delivery through host-owned services | partial | first movie field presents; no durable A/V synchronization, audio not user-confirmed |
| S014 | Two-title isolation | verified | serial-keyed selection; `spider_title_link_isolation` finds no symbol shared between the two title libraries, and each title library sees only its own headers and manifest |
| S015 | First-party C++ builds with Clang | verified | the Clang build of `spiderman_port` |
| S016 | Enter Electro native producers, widescreen, and temporal interpolation | missing | no producer; Record with the stock aspect policy centres the Marvel logo at 16:9, and nothing past it presents (EE-04, issue 0036) |
| S017 | Remaining guest code runs through a per-`Core` Lightrec runtime with no selectable interpreter | partial | 352,889 translated blocks / 1,798,345 instructions, zero interpreter fallback; original-call title dispatch and module invalidation unproven |
| S018 | Spider-Man reaches `dem1` dynamically and resumes the retail movie player through host-owned field boundaries | partial | the STR ring, DMA3 frame callback and all 425 movie fields run on the guest's own CD interrupt service; a turn that exhausts its budget delivers one display field; the overlay loader (`FUN_8001B990`) reads `NAME.bin` into guest heap 1 through the stock CdRead and each read is published as an image by psxport's `publishStockReadLanding` (issue 0031); the run reaches the legal screen, menu and demo. the first demo is `dem1` by the guest's own disc reads (issue 0025) |
| S019 | Representative interactive gameplay conforms on each released host | missing | `warp <level>` reaches player-controlled levels in both titles (`spider::LevelWarp`; Enter Electro since 2026-12-09, issue 0040, `e2m1_t` and `e3m1_t` from New Game); conformance is unmeasured: also needs invalidation, oracle comparison, and per-host frame-time budgets; the attract play check misses two fields in a row (issue 0033, not reproduced 2026-10-16); 2026-10-16 real-window play check: Spider-Man 1 misses 23% of presents after `warp l1a2_t` at auto internal resolution (psxport issue 0161), Spider-Man 2 reaches its title and attract DEMO; its play is not yet play-checked |
| S020 | Load operations complete without loading-only waits; logos cancel through the recovered route | partial | Spider-Man 1: `Boot_init`'s 300-field floor under the boot loads (`spider1::LoadFloor`) is delivered unpresented and unpaced: with no input, presents jump from fence 1700 to 1999 (`scratch/ws/seq1`, PSXPORT_DEBUG=presentseq), where retail held five seconds of black. Start ends each logo movie through `Movie_play`'s last-frame flag (`spider1::ScreenSkip`); with Start at frames 280 and 700 the menu is reached at frame 1900 against 3200 (`scratch/ws/skip1`). The legal screen ends on Start through its own wait. The level-change cover is removed (`spider1::LoadCover`, `PSXPORT_SPIDER1_LOAD_REMOVAL`, default on): the grey freeze `FUN_800604CC` and the `Cover_hold` countdown (about 120 fields) pass undisplayed, so the demo to `l1a2_t` load shows 11 fields instead of 137 (`scratch/load/run_{on,off}_{1,2}`, identical level, mode and player after the load in all four). A warp from a played level waits in mode 3 on the game's own screens, not a hang (issue 0046): the level intro movie (`l1a1_t`, 53 s, Start ends it) and the stage-boundary "[quote removed]" prompt (`l1a3_t`; now the autosave, S022); demo to `l1a2_t` to `l1a1_t` to `l1a3_t` reaches mode 0 with the player each time, identical in two runs with load removal on and in two off (`scratch/stall/proof_load.txt`); death and restart are not reached. Enter Electro unclassified |
| S021 | Spider-Man 1 runs through psxport's multi-title host (in-window picker) | partial | zero arguments open the picker over both titles (`spider::Catalog`), `pick spiderman1` boots the generic `TitleSession` and plays the logo movies, `session return` rebuilds the picker; the run continues through the legal screen, menu and demo (issue 0031). Spider-Man 2 is the catalog's second panel and boots through its own frame driver. A guest stop ends the session with exit status 0 |
| S022 | Stage-boundary autosave and title Continue, both titles (G006) | verified | `spider::StageAutosave` (`game/runtime/stage_autosave.*`) over each title's layout (`PSXPORT_SPIDER1_AUTOSAVE`, `PSXPORT_SPIDER2_AUTOSAVE`, default on): at a level change the save prompt (Spider-Man 1 `Save_prompt` 0x8006F294, Enter Electro FUN_8007A3C4) no longer waits; the shell loads as YES would, the record checksum and tail merge run through the shell's own routines, the record goes into slot 0 of a fresh file image and the title's `Card_write` writes it; psxport `CardAutosave::keptWrite` keeps the bytes as the newest copy (`<card>.autosave.sav`, three backups rotated, host-only) with the "Saving"[quote removed]"HOSTAGE SITUATION" and X starts `l1a3_t`; MEMORY CARD, SAVE GAME DATA, a named save becomes the newest copy (`66df92df`, the record the card holds) with `02c27689` as backup 1. Enter Electro: New Game, `e1m0_t`, warp `e2m1_t` then warp `e3m0_t` save with the icon and no prompt, the second rotating the first into backup 1 (`796a7a31`, `85a69be0`); the menu opens on CONTINUE and X runs `e1m0_t`'s movies into play (the record names the lowest-completion level, retail's choice). Two runs of every route are identical: copies, logs and pictures (`scratch/sm2save2/identity.txt`). The prompt only stops entering e2m1, e3m0, e4m1, e5m1, e5m5, e6m1, e6m4 or at difficulty 0 (issue 0047) |

## Comparison baseline deltas

Each row is a user-visible delta against the original USA PSX releases run in a faithful emulator.

| delta | state | evidence / gap |
|---|---|---|
| Widescreen | partial | Record 684x240 canvas with the retail centre; margins hold only polygons that cross the 4:3 edge — issues 0034, 0035, 0036 |
| 60 fps interpolation | partial | Spider-Man 1 gameplay (S009) |
| Loading removal | partial | level-change cover and boot floor (S020) |
| Controls | partial | forced pad input walks the front-end; deterministic replay exists but a present index is still not content-stable — issue 0009 |
| Speed / cadence | partial | Spider-Man 1 gameplay runs the retail 30 fps (`max(2, K + 1)` fields per frame, spider-man-decomp `docs/notes/frame-loop.md`); Enter Electro is not owned — issue 0038 |
| Platforms | missing | Linux x86-64 asset-free build only; Windows, macOS x86-64/arm64 and Android arm64 have no qualified backend |

## Hosted platform coverage

| platform | state | gap |
|---|---|---|
| Linux x86-64 | partial | asset-free product composition gate passes; authenticated gameplay and release performance unverified |
| Windows x86-64 | missing | no qualified psxport/Lightrec product backend or Spider build contract |
| macOS x86-64 | missing | no qualified backend |
| macOS arm64 | missing | AArch64 emitter, executable-memory/ICache boundary, packaging, gameplay |
| Android arm64-v8a | missing | AArch64 backend, shared Android packaging/runtime, touch layer, device performance |

**Current focus:** S008 — a native outcode pass with a signed left bound and a symmetric frustum (issue 0034), then S019 conformance in levels reached by `warp <level>`.

