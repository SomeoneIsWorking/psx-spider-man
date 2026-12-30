#pragma once

#include "render/prompt_icons.h"
#include "replay/layout.h"
#include "runtime/controls.h"
#include "runtime/level_warp.h"
#include "runtime/load_cover.h"
#include "runtime/options_menu.h"
#include "runtime/shell_overlay.h"
#include "runtime/stick_camera.h"
#include "runtime/web_moves.h"
#include "runtime/web_zip.h"
#include "stock_pad_buffers.h"

#include <array>
#include <cstdint>

namespace spider::enterelectro {

// submitFrame: ResetGraph(1), PutDispEnv(db+0x5C), PutDrawEnv(db), DrawOTag(db->ot+0x3FFC); the
// only caller of DrawOTag 0x8008E574.
inline constexpr std::uint32_t submitFrameAddress = 0x8006BE98u;

// libetc VSync 0x80091604..0x8009177B; VSync(-1) returns the VBlank count at 0x800C082C.
inline constexpr std::uint32_t vsyncAddress = 0x80091604u;
inline constexpr std::uint32_t libetcVblankCountAddress = 0x800C082Cu;

// libapi DMACallback 0x8009D174 (SLUS_008.75's 0x8009152C, word for word) keeps channel ch's
// callback at this base + 4*ch; FUN_8009CFF4 dispatches it.
inline constexpr std::uint32_t guestDmaCallbackTable = 0x800C12B8u;

// Overlay_load FUN_8001E8E4 links its descriptors at [gp+0x610], the next at +0x3C; Overlay_call
// FUN_8001EE40(name, entry, a, b) runs the descriptor's entry table at +0xC.
inline constexpr OverlayList overlayList{.head = 0x800C1D74u, .next = 0x3Cu};

// The overlay loader FUN_8001E8E4 relocates NAME.bin by NAME.rel through FUN_8001EEF0(rel, bin).
// bin is a block of the allocator FUN_8007032C, whose 8-byte header ends in its size << 4 | flags.
inline constexpr std::uint32_t overlayRelocator = 0x8001EEF0u;
inline constexpr std::uint32_t heapBlockHeaderBytes = 8u;

// PadInitDirect 0x800960AC from FUN_80076050; FUN_80076498 copies both 0x22-byte records each
// frame.
inline constexpr psx::input::StockPadBuffers::Layout padBuffers{
    .slot0Buffer = 0x800B2CC0u,
    .slot1Buffer = 0x800B2CE2u,
};

// The gameplay loop FUN_80031D40 runs while the main mode word (gp+0x82C) is zero; main 0x80031F54
// then switches on it, 3 being the level route that loads the name at 0x800B3184 (+4 of the game
// record 0x800B3180). Field_spin FUN_80069154(n) spins until the field counter 0x800C2434
// (gp+0xCD0, the VBlank callback's) is n past its value at the call. The loop's idle wait
// Field_spin(1) at 0x80031E6C runs only when the counter did not move during the update and draw;
// its frame wait Field_spin(1) at 0x80031E8C, before DrawSync(1) and submitFrame, always does. A
// frame lasts max(2, K + 1) fields when its work crossed K field edges: Spider-Man 1's
// GameLoop_run, at 30 fps.
inline constexpr std::uint32_t fieldSpin = 0x80069154u;
inline constexpr std::uint32_t gameLoopIdleWaitReturn = 0x80031E74u;
inline constexpr std::uint32_t gameLoopFrameWaitReturn = 0x80031E94u;
inline constexpr std::uint32_t gameLoopFieldsPerFrame = 2u;

// The level table 0x800A3638 (title, name, three words; FUN_8001A700 walks at most 24 rows) and
// the level script's change-level command (0xB5 in FUN_80066D84): FUN_80069E28 copies at most 9
// characters of the name to 0x800B3184 and the mode word takes 3. 0x800C28F4 is non-zero while an
// attract demo plays (FUN_8001935C blinks its caption; the pause menu FUN_80019848 refuses).
inline constexpr spider::LevelWarp::Layout levelWarpLayout{
    .levelTable = 0x800A3638u,
    .rowBytes = 20u,
    .rowLimit = 24u,
    .nameCapacity = 9u,
    .levelName = 0x800B3184u,
    .modeState = 0x800C1F90u,
    .levelSelector = 3u,
    .demoPlayback = 0x800C28F4u,
};

// The level change's cover (RE: Spider-Man 1's, instruction for instruction): Screen_exitTint
// 0x8006B058 arms Cover_hold and the mode handlers of main 0x80031F54 spin on it.
// PSXPORT_SPIDER2_LOAD_REMOVAL (runtime.cpp).
extern const LoadCover loadCover;

// The web zip mod's setting (runtime.cpp) and its layout. The engine is Spider-Man 1's with the
// player record grown (spider-man-decomp docs/notes/web-zip.md); Ray_begin writes up to +0x90.
extern psx::config::Var<long> webZipSetting;
inline constexpr WebZip::Layout webZipLayout{
    .title = "Enter Electro",
    .setting = &webZipSetting,
    .demoPlayback = levelWarpLayout.demoPlayback,
    .playerList = 0x800C21F4u,
    .playerUpdate = 0x80045C30u,
    .ray = {.begin = 0x8007F2D4u, .cast = 0x800818F4u},
    .zipValidate = 0x80058148u,
    .swingValidate = 0x8005827Cu,
    .swingTry = 0x80056554u,
    .zipAheadTry = 0x80056208u,
    .animSet = 0x8005F820u,
    .position = 0x4u,
    .velocity = 0x48u,
    .surfaceNormal = 0x8Cu,
    .animationFrame = 0x10Cu,
    .animation = 0x10Eu,
    .wallFrame = 0x93Cu,
    .onWall = 0xC08u,
    .bodyRadius = 0x1044u,
    .padRecord = 0xF90u,
    .state = 0xFACu,
    .controlLock = 0xFA8u,
    .scripted = 0x190u,
    .webLine = 0x1000u,
    .zipBlockers = {0x944u, 0xFD8u, 0x560u},
    .zipTarget = 0xF40u,
    .zipNormal = 0xF20u,
    .zipFrom = 0x578u,
    .zipAimed = 0x950u,
    .zipTurn = 0xF78u,
    .aimRequest = 0x55Cu,
    .aimBlockers = {0xE1Cu, 0xE4Cu, 0xFF8u},
    .aimMarker = 0xF68u,
};

// Player_web 0x8005565C and the pad's button setup; RE: spider-man-decomp docs/notes/web-moves.md.
inline constexpr WebMoves::Layout webMovesLayout{
    .playerWeb = 0x8005565Cu,
    .playerList = webZipLayout.playerList,
    .demoPlayback = levelWarpLayout.demoPlayback,
    .padRecord = webZipLayout.padRecord,
    .scripted = webZipLayout.scripted,
    .stickDown = 0xFBDu,
    .stickRight = 0xFBEu,
    .webSeen = 0x930u,
    .webFromRun = 0x934u,
};
inline constexpr ButtonSetup buttonSetup{.stock = 0x800B29B8u, .chosen = 0x800B2B08u};

// The OPTIONS of the title menu and of the pause menu; RE: spider-man-decomp docs/notes/menus.md.
inline constexpr OptionsMenu::Layout optionsMenuLayout{
    .overlays = overlayList,
    .shellOptionsPage = 0x6810u,
    .idleFrames = 0x800C27B4u,
    .playerList = webZipLayout.playerList,
    .menuAdd = 0x80018380u,
    .menuIsChosen = 0x8001859Cu,
    .menuRowBytes = 0x20u,
    .pauseMenu = 0x800C18C8u,
    .restartText = 0x800A3838u,
    .optionsText = 0x800C1A7Cu,
};

// The gameplay loop's draw, which replay interpolation runs again: Render_walk 0x800316FC, then
// OT_compact 0x8008BFA8 (0x80030ACC between them is empty). The object lists are in Render_walk's
// order; 0x800C21B0 is Enter Electro's own. While [0x800C2050] is set the loop draws one object's
// screen through 0x80031CC0 instead, which is not replayed.
inline constexpr std::array<std::uint32_t, 10> objectLists{0x800C2714u,
                                                           0x800C2324u,
                                                           0x800C21F4u,
                                                           0x800C21F8u,
                                                           0x800C2328u,
                                                           0x800C1E58u,
                                                           0x800C21B0u,
                                                           0x800C1E1Cu,
                                                           0x800C2330u,
                                                           0x800C1EC8u};
inline constexpr replay::Layout replayLayout{
    .title = "Enter Electro",
    .renderWalk = 0x800316FCu,
    .orderingTableCompact = 0x8008BFA8u,
    .drawBuffer = 0x800C2484u,
    .camera = {.update = 0x8007D4C4u,
               .buildView = 0x8007C2D0u,
               .orientation = 0x1CCu,
               .shakenOrientation = 0x1FCu,
               .previousOrientation = 0x1ECu,
               .mode = 0x288u,
               .timeLeft = 0x2A4u,
               .created = 0x800C2998u,
               .slerp = 0x80078088u,
               .multiply = 0x80077930u},
    .objects = {.lists = objectLists,
                .turn = 0x148u,
                .animation = webZipLayout.animation,
                .precomputedPose = 0x168u,
                .poseFetch = 0x8001053Cu,
                .bankPartTables = 0x800ACEE8u},
    .clock = {.fields = 0x800C243Cu, .lastDrawn = 0x800C2AB4u},
};
inline constexpr render::PromptIcons::Layout promptIconsLayout{.textures = 0x800AFFE8u};

// The player's own camera; RE: spider-man-decomp docs/notes/camera.md.
inline constexpr std::array<std::uint32_t, 5> cameraOrbitModes{3u, 0xFu, 0x10u, 0x11u, 0x13u};
inline constexpr std::array<std::uint32_t, 3> cameraOpenModes{0x10u, 0x11u, 0x13u};
inline constexpr StickCamera::Layout stickCameraLayout{
    .steer = 0x8007C448u,
    .follow = 0x8007E7BCu,
    .setYaw = 0x8007D16Cu,
    .slerp = replayLayout.camera.slerp,
    .steerSlerpReturn = 0x8007C52Cu,
    .scriptYawReturn = 0x80067CCCu,
    .readStick = 0x800528CCu,
    .heading = 0x8005CA34u,
    .ray = webZipLayout.ray,
    .cameraList = 0x800C299Cu,
    .playerList = webZipLayout.playerList,
    .demoPlayback = levelWarpLayout.demoPlayback,
    .pauseMenu = optionsMenuLayout.pauseMenu,
    .elevation = 0x800C2990u,
    .radius = 0x800C2994u,
    .yawTime = 0x800C2CACu,
    .focusOffset = 0x800B3234u,
    .cameraRay = 0x800C29E8u,
    .aimPitch = 0x800C2304u,
    .aimYaw = 0x800C2314u,
    .aimHeading = 0x800C2320u,
    .focus = 0xECu,
    .orientation = replayLayout.camera.orientation,
    .distance = 0x1B8u,
    .yaw = 0x21Eu,
    .mode = replayLayout.camera.mode,
    .orbitModes = cameraOrbitModes,
    .openModes = cameraOpenModes,
    .position = webZipLayout.position,
    .surfaceNormal = webZipLayout.surfaceNormal,
    .wallFrame = webZipLayout.wallFrame,
    .ceilingFrame = 0x940u,
    .unseen = 0x5ACu,
    .padRecord = webZipLayout.padRecord,
    .controlLock = webZipLayout.controlLock,
    .scripted = webZipLayout.scripted,
    .aiming = webZipLayout.zipBlockers[0],
    .turnTarget = 0xF70u,
    .turnFields = webZipLayout.zipTurn,
    .pushDown = 0xFBDu,
    .pushRight = 0xFBEu,
    .aimBlockers = webZipLayout.aimBlockers,
};

} // namespace spider::enterelectro
