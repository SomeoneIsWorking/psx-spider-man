# Codemap

Where code lives in the Spider-Man port. Capability state is in `docs/project-state.md`, feature hops in
`docs/features.md`, the evidence chain in the decomp (`external/spider-man-decomp/docs/re-frontier.md`), atomic work in
`docs/issues/`. A title's identity is in `titles/<title>/title.json`; its named addresses are in the decomp's
symbol map (`external/spider-man-decomp/config/symbols/`) and, until plan 0001 lands, its facts headers.

Product path: `run.sh` → the framework main (`psxport_add_product`, target `spiderman_port`) →
`psx::host::ProductHost` over `spider::Catalog` (in-window picker; `pick spiderman1|spiderman2`) →
`TitleSession` → the title's `Runtime` → its `FrameDriver::stepFrame` on psxport's Lightrec executor.

Frame loop: Spider-Man 1 owns its gameplay loop (`GameLoop_run`): the frame wait delivers the two fields a logic frame owes, or the edges the guest clock reached, as one present, and replay interpolation draws the in-between. Enter Electro (`titles/spiderman2/frame_driver.cpp`) replaces `Field_spin` `0x80069154`: the gameplay loop's frame wait is the same two-field wait, its idle wait is dropped, and every other spin waits its n edges from the call; the in-betweens are the same shared `game/replay/`; in both, `executeGameplayFrame` (`game/execution/guest_execution.*`) runs a frame whose work crosses a field edge on to its own wait; libetc VSync waits stay replaced as before.

## Placement rules

- `titles/spiderman1/` holds what is measured out of `SLUS_008.75`, in namespace `spider::spider1`;
  `titles/spiderman2/` holds `SLUS_013.78`, in `spider::enterelectro`.
- `game/` holds what both titles share, in namespace `spider` (`spider::render` under `game/render/`), and
  names no title address. A title differs from the shared owner by subclass and virtual override only.
- Includes name the owning directory: `"runtime/runtime.h"` under `game/`, `"spiderman1/runtime.h"` under
  `titles/`; psxport headers are bare.
- psxport (`external/psxport`, a link to the live checkout) owns the mechanism: the executor, override keys,
  stock libcd/libgte/VSync/pad/DMA classes, `Crt0Boot`, presentation. A title supplies addresses.

## Owners

| Owner | Path | What it owns |
|---|---|---|
| `spider::Runtime` | `game/runtime/runtime.*` | The shared `GameRuntime`: `StockVSync`, `StockPadBuffers`, `StockDmaCallbacks` over each title's libapi table, the analog pad (both decoders read ID 0x73), Record, the stock aspect policy |
| `spider::reportExecutionResult` | `game/execution/guest_execution.*` | The report of a guest turn that stopped without returning; turns run through psxport's `dispatchGuestNow`/`dispatchGuestUntilExitNow` |
| `spider::DebugMenu` | `game/runtime/debug_menu.*` | Each title's debug menu (psxport `TitleDebugMenu`): the warp catalogue of the guest level table's names, reached through `DebugMenu::runningWarp<FrameDriver>` (each frame driver's `levelWarp()`) |
| `spider::LevelWarp` | `game/runtime/level_warp.*` | The level arrival over a title's `LevelWarp::Layout`: the level script's change-level exit (name, selector 3, demo flag cleared), raised at the frame boundary its frame driver names |
| `spider::StageAutosave` | `game/runtime/stage_autosave.*` | Over each title's `StageAutosave::Layout` (in its `runtime.cpp`, `PSXPORT_SPIDER{1,2}_AUTOSAVE`, default on): the stage-boundary `Save_prompt` replaced by the shell's own save steps into a fresh file image, kept by psxport `CardAutosave`; the player's save-list writes kept too; the front end's first `Costume_set` loads the newest copy so the menu opens on CONTINUE |
| `spider::rewordSaves` | `game/runtime/save_wording.*` | The memory card messages worded as saved games: rewritten in place through each title's `TextTable` before the program starts (plan 0057) |
| `spider::titlePainting` | `game/runtime/title_painting.*` | The title screen's painting from `CD.WAD`, both titles' selector panel (`Runtime::panelArt`; decomp `docs/notes/archive.md`) |
| `spider::WebZip` | `game/runtime/web_zip.*` | The web zip mod for both titles over each title's `WebZip::Layout` (`guest_layout.h`, `guest_facts.h`; `PSXPORT_SPIDER{1,2}_WEB_ZIP`): R2 on a wall zips up it and R1 in the targeting mode (L1) zips to the aimed surface, both through the game's own zip state; for a target on his own wall it steers the flight clear of the wall; each title session is its `WebZip::Owner` (decomp `docs/notes/web-zip.md`) |
| `spider::shellBase` | `game/runtime/shell_overlay.*` | The loaded shell's code base from `Overlay_load`'s descriptor list (each title's `OverlayList`) |
| `spider::spiderMan1Keys`, `enterElectroKeys`, `touchControls` | `game/runtime/controls.*` | Both titles' actions with their keys and buttons, the touch layout and which of its buttons show in play, paused and in the front end, and the stock button setup kept in the games (`docs/controls.md`) |
| `spider::WebMoves` | `game/runtime/web_moves.*` | A web move by the d-pad and Web while the stick runs: `Player_web` gets the move's direction |
| `spider::StickCamera` | `game/runtime/stick_camera.*` | The player's own camera in both games: yaw and elevation from the right stick, mouse and screen drag into `Camera_follow`, the eye kept inside the walls after `Camera_steer`, given back to the game after a rest; once a tick from `DrawReplay::renderWalkOverride`; also the targeting mode's view |
| `spider::CollisionRay` | `game/runtime/collision_ray.*` | The engine's collision ray cast from native code (`WebZip`, `StickCamera`) |
| `spider::OptionsMenu` | `game/runtime/options_menu.*` | The shell's OPTIONS page and the pause menu's added row open the port's menu; the attract demo held back and the closing buttons withheld |
| `spider::SoundSettings` | `game/runtime/sound_settings.*` | The games' sound levels as settings (`PSXPORT_SPIDER{1,2}_*_VOLUME`, `_MONO`) written to the live and the record words |
| `spider::render::PromptIcons` | `game/render/prompt_icons.*` | The Cross and Triangle pictures of the prompts, found in the game's texture table by name, drawn as the set key or button |
| `spider::render::FaceClip` | `game/render/face_clip.*` | The cut of faces next to the eye at the picture's edges, which retail makes at a fixed 4:3 width (issue 0073); a piece's word is its place cut down to the pixel, as the GTE writes one (issue 0090) |
| `spider::render::SplitGrid` | `game/render/split_grid.*` | A near face drawn in pieces: each grid vertex's place, depth and texel fraction, the edge steps and the widened cull flags (issue 0066) |
| `spider::render::ViewCorner` | `game/render/view_corner.*` | A face corner's exact view position from its noted place, for the cut and the split |
| `spider::replay::DrawReplay` | `game/replay/draw_replay.*` | Both games' replay interpolation over each title's `replay::Layout` (`game/replay/layout.h`; `replayLayout` in `guest_layout.h`, `guest_facts.h`): the `Render_walk` override that samples the motion before each real draw, the `Camera_update` override that gives a replay the tick's own objects, the psxport `ReplayFrame`; each title session is its `DrawReplay::Owner` |
| `replay::DrawSection` | `game/replay/draw_section.*` | The replayed section: `Render_walk` then `OT_compact` into the current draw buffer's OT, and the chain head it links |
| `replay::ObjectMotion` | `game/replay/object_motion.*` | The object lists' track: position, angles, an articulated record's rotation MATRIX and a precomputed pose, scale and colour, paired by record, model and bank |
| `replay::PoseBlend` | `game/replay/pose_blend.*` | The `Pose_fetch` override: records each real draw's fetched poses and blends a replay's fetch toward them |
| `replay::CameraBlend` | `game/replay/camera_blend.*` | The `Camera_buildView` override: an in-between builds its view from the eye and unshaken orientation blended from the last real draw's, plus the tick's shake; a camera the game cut is shown as the later tick |
| `replay::ClockMotion` | `game/replay/clock_motion.*` | The field clock the draw animates scrolling textures from, blended for an in-between |
| pose parts | `game/replay/pose_parts.*` | An articulated pose's part count, read and part-by-part blend |
| menu skin | `assets/menu/`, `tools/art/menu_art.py`, `spider_menu_skin` in `CMakeLists.txt` | One page and style sheet, a picture per title, the font; staged per title into `<build>/menu/` |
| `spider::Catalog`, `createCatalog` | `game/product/catalog.*` | Both identities and runtimes, provisioned under `scratch/assets` |
| `spider::render::*` | `game/render/` | Both titles' screen widening (`ScreenLayout`, `ScreenWidening` and its owners, linked in `spider_shared`); render contracts not linked by the product (`spider_render_contracts` and the `mesh_*` tests): frame envelope, libgpu env records, scene ids, mesh decode |
| `spider1::Runtime` | `titles/spiderman1/runtime.*` | `startProgram` (crt0, retail main), `StockLibgte`/`StockLibcd` bindings, the session, overlay landings |
| `spider1::Session`, `session(core)` | `titles/spiderman1/session.*` | Per-Core state outside guest RAM: the `StreamDriver` |
| `spider1::FrameDriver` | `titles/spiderman1/frame_driver.*` | Retail main as host turns through an injectable `ExecuteSlice`: the `Field_wait` override (the gameplay frame wait as one present of its owed fields, any other wait one field per step), the other boundaries (`ResetGraph` VSync, the retail STR player's three VSyncs, a dry `StGetNext`, a spent budget) as one field and one fence; the CdInit, DMA-timeout and VSyncCallback overrides |
| `spider1::StreamDriver` | `titles/spiderman1/stream_driver.*` | The `StGetNext` override: super-call, controller pump on a dry poll, the field that poll waited through |
| `spider1::CdInitialization` | `titles/spiderman1/cd_initialization.*` | The retail `CdInit` body: four callback slots and the CD interrupt arm |
| `spider1::LevelTimers` | `titles/spiderman1/level_timers.*` | The waits of a level's script objects (0x8003E5BC), one tick longer while a script plays the player, as the console's longer frames made them (issue 0078) |
| `spider1::LoadFloor` | `titles/spiderman1/load_floor.*` | The `Pad_read` poll loops with no wait of their own, one field per poll: `Boot_init`'s 300-field load floor (unpresented), the comic cover before a chapter and the marketing still (shown; issue 0062) |
| `LoadCover` | `game/runtime/load_cover.*` | Loading removal in both games (`PSXPORT_SPIDER1_LOAD_REMOVAL`, `PSXPORT_SPIDER2_LOAD_REMOVAL`): the level-change cover's `Cover_hold` spin and the freeze capture pass their fields unpresented; each title gives its layout (`spiderman1/load_floor.cpp`, `spiderman2/runtime.cpp`). The first game's boot floor is gated by it too |
| `spider1::ScreenSkip` | `titles/spiderman1/screen_skip.*` | Start on a screen the player does not control: a movie ends through `Movie_play`'s last-frame flag |
| `spider1::FieldClock` | `titles/spiderman1/field_clock.*` | The field count and the `VSync(0)` answer from the guest's own words |
| facts | `titles/spiderman1/platform_facts.h`, `guest_layout.h` | Every named `SLUS_008.75` address, word and threshold, the level warp layout, the overlay list |
| `enterelectro::Runtime` | `titles/spiderman2/runtime.*` | The `submitFrame` override, the frame driver, the draw replay, the overlay loader, the stage autosave layout, the web zip setting, the run report |
| `enterelectro::Session` | `titles/spiderman2/session.*` | Per-Core state outside guest RAM: the web zip, the HUD edges, the draw replay |
| `enterelectro::OverlayLoader` | `titles/spiderman2/overlay_loader.*` | The overlay relocator `FUN_8001EEF0` override: each relocated `NAME.bin` heap block becomes one code image |
| `enterelectro::FrameDriver` | `titles/spiderman2/frame_driver.*` | Enters crt0 at the admitted entry; one budgeted turn and one fence per host step delivering `Timing::takeStepFields` fields, each clocking the SPU, presented if `submitFrame` ran; the level warp, applied when a turn stopped in the gameplay loop's frame wait (`Field_spin` returning to `0x80031E94`) |
| facts | `titles/spiderman2/guest_facts.h` | `submitFrame`, VSync and its counter, the libapi DMA callback table, the overlay relocator and heap block header, pad buffers, the overlay list, the gameplay loop's frame wait and the level warp layout |
| tests | `tests/` | Each title's owners through the shipping sources, the catalog, mesh contracts, link isolation, the picker |
| tools | `tools/` | Launcher, provisioning, title catalog |

## The frame turn

| Hop | Owner |
|---|---|
| product spine | `ProductHost` → `TitleSession`: `admitExecutable` → `Runtime::registerOverrides` → `startProgram` |
| Spider-Man 1 step | `spider1::FrameDriver::stepFrame`: apply an armed warp, run one turn, service its stop (VSync, movie field, dry `StGetNext`, spent budget) as one field and one fence |
| Spider-Man 2 step | `enterelectro::FrameDriver::stepFrame`: one budgeted turn, one fence |
| presentation | psxport `FramePresenter::commit`; Record widens the canvas at 16:9 and keeps the retail centre |

## Input, CD, widescreen

| Concern | Owner |
|---|---|
| host pad | psxport `Pad`, serviced by `LogicFrame::begin` once per delivered field |
| guest pad buffers | `spider::Runtime::deliverPad` → `StockPadBuffers` |
| stock libcd | `StockLibcd` bound in `spider1::Runtime::registerOverrides`; CD reads are synchronous |
| CD interrupt | the guest's own handler `0x8008DA24` through Lightrec, armed by `CdInitialization` |
| overlay code | `spider1::Runtime::stockCdReadLanded` → `publishStockReadLanding` over `overlayHeapArena` |
| widescreen | `spider::Runtime::guestWidescreenProjection` (stock aspect policy). Both titles' culls compare against `render::ScreenBounds` (`game/render/screen_window.*`); each title's `runtime.cpp` names its addresses in a `render::ScreenLayout` and installs `render::ScreenWidening` (`game/render/screen_widening.*`). The owners are `ViewPublish` (planes), `ScreenCull` (passes), `FaceWriter`, `SplitGrid` (subdivision grid flags), `FaceClip` (near faces cut at the edges) and `IrisWipe` (the transition iris's side panels, `game/render/iris_wipe.*`), `HudEdges` (each HUD packet to the picture edge on its half, the timer left in the middle, `game/render/hud_edges.*`; each title session is its `HudEdges::Owner`), `PauseScreen` (the backing and every button streak out to the edges, `game/render/pause_screen.*`), `ScreenCopy` (a whole-screen `MoveImage` with its margins, `game/render/screen_copy.*`) and `ExitTint` (the level-exit tint's row read and write as a `present::Recolour`, `game/render/exit_tint.*`) |
| native depth | `render::ScreenCull` (`game/render/screen_cull.*`): the packed and flagged passes open the depth unit; the packed passes (whose faces the guest writer, Spider-Man 1 0x8007C4D8, stores under their site) and `render::FaceWriter` (the flagged faces' writer) are marked `Polygon` (issue 0045) |

## Where does it go?

| Responsibility | Owner |
|---|---|
| A title serial, hash or header word | `titles/<title>/title.json`, read through CMake definitions |
| A measured address | the title's facts header, at a name; `kUnattributed…` when the role is unknown |
| Behaviour only one title has | that title's `Runtime` override or session under `titles/<title>/` |
| A display field or presentation fence | the title's `FrameDriver`, and only there |
| A native override | `psx::cpu::installNativeOverride` from the owning module's install |
| A debug route to a level or screen | a verb in the title's `DebugMenu` (psxport `TitleDebugMenu`) the title's frame driver applies at a frame boundary through the guest's own route |
| Executor, presentation, stock library mechanics | psxport |
