// Named SLUS_008.75 guest addresses the title's native owners read or write.
#pragma once

#include "render/prompt_icons.h"
#include "replay/layout.h"
#include "runtime/controls.h"
#include "runtime/level_warp.h"
#include "runtime/options_menu.h"
#include "runtime/shell_overlay.h"
#include "runtime/stick_camera.h"
#include "runtime/web_moves.h"
#include "runtime/web_zip.h"

#include <array>
#include <cstdint>

namespace spider::spider1 {

// The current level name, beside the mode argument block at 0x800A5688.
inline constexpr uint32_t levelName = 0x800A568Cu;
// Game_armour in the game record: the Spider-Armor he left the last level in (a byte).
inline constexpr uint32_t recordArmour = 0x800A5701u;
// Game_costume in the game record (a byte).
inline constexpr uint32_t recordCostume = 0x800A5704u;
// Gameplay loop FUN_8002C174 runs while zero; the value it stops on is main's jump table selector.
inline constexpr uint32_t primaryModeState = 0x800B4F34u;
// FUN_8005E748(n): spins until the field counter is n past its value at the call.
inline constexpr uint32_t fieldWait = 0x8005E748u;
inline constexpr uint32_t fieldCounter = 0x800B5468u;
// FUN_8002C174's two waits: the idle one only when no field passed during the work, then the
// frame wait before DrawSync and the submit. A frame lasts max(2, K + 1) fields.
inline constexpr uint32_t gameLoopIdleWaitReturn = 0x8002C274u;
inline constexpr uint32_t gameLoopFrameWaitReturn = 0x8002C294u;
inline constexpr uint32_t gameLoopFieldsPerFrame = 2u;

// The object lists in Render_walk's order; the player's record heads its own.
inline constexpr std::uint32_t playerList = 0x800B5268u;
inline constexpr std::array<std::uint32_t, 9> objectLists{0x800B566Cu,
                                                          0x800B5394u,
                                                          playerList,
                                                          0x800B526Cu,
                                                          0x800B5398u,
                                                          0x800B5234u,
                                                          0x800B4E2Cu,
                                                          0x800B53A0u,
                                                          0x800B4E6Cu};
// The gameplay loop's draw, which replay interpolation runs again; RE: spider-man-decomp
// docs/notes/frame-loop.md, camera.md and object-draw.md.
inline constexpr replay::Layout replayLayout{
    .title = "Spider-Man 1",
    .renderWalk = 0x8002BD5Cu,
    .orderingTableCompact = 0x8007F930u,
    .drawBuffer = 0x800B54A8u,
    .camera = {.update = 0x80071378u,
               .buildView = 0x800701F0u,
               .orientation = 0x1E4u,
               .shakenOrientation = 0x214u,
               .previousOrientation = 0x204u,
               .mode = 0x2A0u,
               .timeLeft = 0x2BCu,
               .created = 0x800B5830u,
               .slerp = 0x8006CB24u,
               .multiply = 0x8006C3CCu},
    .objects = {.lists = objectLists,
                .turn = 0x160u,
                .animation = 0x126u,
                .precomputedPose = 0x180u,
                .poseFetch = 0x80010614u,
                .bankPartTables = 0x800A0914u},
    .clock = {.fields = 0x800B546Cu, .lastDrawn = 0x800B5954u},
};

// Non-zero while the level runs as an attract demo: FUN_80017AF4 draws the DEMO caption.
inline constexpr uint32_t demoPlayback = 0x800B5778u;
// FUN_80018800's level table at 0x800974A4 (20-byte rows, 34 at most) and the change-level command
// (0xB5 in FUN_8005C7EC): a name of at most 9 characters in levelName and selector 3 in
// primaryModeState.
inline constexpr LevelWarp::Layout levelWarpLayout{
    .levelTable = 0x800974A4u,
    .rowBytes = 20u,
    .rowLimit = 34u,
    .nameCapacity = 9u,
    .levelName = levelName,
    .modeState = primaryModeState,
    .levelSelector = 3u,
    .demoPlayback = demoPlayback,
};

// The web zip mod's setting (runtime.cpp) and its layout; RE: spider-man-decomp
// docs/notes/web-zip.md.
extern psx::config::Var<long> webZipSetting;
inline constexpr WebZip::Layout webZipLayout{
    .title = "Spider-Man 1",
    .setting = &webZipSetting,
    .demoPlayback = demoPlayback,
    .playerList = playerList,
    .playerUpdate = 0x8003EC34u,
    .ray = {.begin = 0x80072CF4u, .cast = 0x80075310u},
    .zipValidate = 0x8004FB2Cu,
    .swingValidate = 0x8004FC60u,
    .swingTry = 0x8004E370u,
    .zipAheadTry = 0x8004E01Cu,
    .animSet = 0x8005633Cu,
    .position = 0x4u,
    .velocity = 0x60u,
    .surfaceNormal = 0xA4u,
    .animationFrame = 0x124u,
    .animation = 0x126u,
    .wallFrame = 0x8F8u,
    .onWall = 0xBC4u,
    .bodyRadius = 0xFCCu,
    .padRecord = 0xF28u,
    .state = 0xF3Cu,
    .controlLock = 0xF38u,
    .scripted = 0x1A8u,
    .webLine = 0xF8Cu,
    .zipBlockers = {0x900u, 0xF68u, 0x548u},
    .zipTarget = 0xEDCu,
    .zipNormal = 0xEBCu,
    .zipFrom = 0x55Cu,
    .zipAimed = 0x90Cu,
    .zipTurn = 0xF14u,
    .aimRequest = 0x544u,
    .aimBlockers = {0xDD0u, 0xE00u, 0xF84u},
    .aimMarker = 0xF04u,
};

// Player_web 0x8004D518 and the pad's button setup; RE: spider-man-decomp docs/notes/web-moves.md.
inline constexpr WebMoves::Layout webMovesLayout{
    .playerWeb = 0x8004D518u,
    .playerList = webZipLayout.playerList,
    .demoPlayback = demoPlayback,
    .padRecord = webZipLayout.padRecord,
    .scripted = webZipLayout.scripted,
    .stickDown = 0xF4Du,
    .stickRight = 0xF4Eu,
    .webSeen = 0x8ECu,
    .webFromRun = 0x8F0u,
};
inline constexpr ButtonSetup buttonSetup{.stock = 0x800A4DE4u, .chosen = 0x800A4F34u};

// Overlay_load 0x8001B990 links its descriptors at [gp+0x5C8], the next at +0x2C.
inline constexpr OverlayList overlayList{.head = 0x800B4DBCu, .next = 0x2Cu};

// The OPTIONS of the title menu and of the pause menu; RE: spider-man-decomp docs/notes/menus.md.
inline constexpr OptionsMenu::Layout optionsMenuLayout{
    .overlays = overlayList,
    .shellOptionsPage = 0xCA84u,
    .idleFrames = 0x800B56F4u,
    .playerList = playerList,
    .menuAdd = 0x80016B30u,
    .menuIsChosen = 0x80016C64u,
    .menuRowBytes = 0x1Cu,
    .pauseMenu = 0x800B49D8u,
    .restartText = 0x8009776Cu,
    .optionsText = 0x800B4B90u,
};
inline constexpr render::PromptIcons::Layout promptIconsLayout{.textures = 0x800A3A14u};

// The player's own camera; RE: spider-man-decomp docs/notes/camera.md.
inline constexpr std::array<std::uint32_t, 4> cameraOrbitModes{3u, 0xFu, 0x10u, 0x11u};
inline constexpr std::array<std::uint32_t, 2> cameraOpenModes{0x10u, 0x11u};
inline constexpr StickCamera::Layout stickCameraLayout{
    .steer = 0x80070368u,
    .follow = 0x80072428u,
    .setYaw = 0x80071054u,
    .slerp = replayLayout.camera.slerp,
    .steerSlerpReturn = 0x8007044Cu,
    .scriptYawReturn = 0x8005D464u,
    .readStick = 0x8004AB30u,
    .heading = 0x80053A54u,
    .ray = webZipLayout.ray,
    .cameraList = 0x800B5834u,
    .playerList = webZipLayout.playerList,
    .demoPlayback = demoPlayback,
    .pauseMenu = optionsMenuLayout.pauseMenu,
    .elevation = 0x800B5828u,
    .radius = 0x800B582Cu,
    .yawTime = 0x800B5B60u,
    .focusOffset = 0x800A573Cu,
    .cameraRay = 0x800B5888u,
    .aimPitch = 0x800B5374u,
    .aimYaw = 0x800B5384u,
    .aimHeading = 0x800B5390u,
    .focus = 0x104u,
    .orientation = replayLayout.camera.orientation,
    .distance = 0x1D0u,
    .yaw = 0x236u,
    .mode = replayLayout.camera.mode,
    .orbitModes = cameraOrbitModes,
    .openModes = cameraOpenModes,
    .position = webZipLayout.position,
    .surfaceNormal = webZipLayout.surfaceNormal,
    .wallFrame = webZipLayout.wallFrame,
    .ceilingFrame = 0x8FCu,
    .unseen = 0x580u,
    .padRecord = webZipLayout.padRecord,
    .controlLock = webZipLayout.controlLock,
    .scripted = webZipLayout.scripted,
    .aiming = webZipLayout.zipBlockers[0],
    .turnTarget = 0xF0Cu,
    .turnFields = webZipLayout.zipTurn,
    .pushDown = 0xF4Du,
    .pushRight = 0xF4Eu,
    .aimBlockers = webZipLayout.aimBlockers,
};

// VSync(0) clock: pointer to the horizontal counter, its rebased baseline, last VSync field, and
// the GPU status word the VSync tail reads.
inline constexpr uint32_t horizontalCounterPointer = 0x800B0FA4u;
inline constexpr uint32_t horizontalCounterBaseline = 0x800B0FA8u;
inline constexpr uint32_t lastVsyncField = 0x800B0FACu;
inline constexpr uint32_t gpuStatusWord = 0x800B0FA0u;

// Field-callback registration entry.
inline constexpr uint32_t vsyncCallbackRegistration = 0x8008B8CCu;
// The one callback the game registers, at boot; it alone counts fieldCounter.
inline constexpr uint32_t fieldCallback = 0x8005E510u;
// Stock GPU DMA timeout arm; answered from the title field counter instead of guest libetc.
inline constexpr uint32_t gpuDmaTimeoutStart = 0x80083C60u;
inline constexpr uint32_t gpuDmaTimeoutDeadline = 0x800B0F64u;
inline constexpr uint32_t gpuDmaTimeoutPollCount = 0x800B0F68u;
inline constexpr uint32_t gpuDmaTimeoutFieldBudget = 240u;
// Instructions the retail timeout body would have run, for the executor budget.
inline constexpr uint32_t gpuDmaTimeoutRetailInstructions = 13u;

// Return address crt0's `jal main` at 0x80087438 leaves in $ra.
inline constexpr uint32_t crt0MainReturn = 0x80087440u;

} // namespace spider::spider1
