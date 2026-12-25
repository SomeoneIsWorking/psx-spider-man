// Named SLUS_008.75 guest addresses the title's native owners read or write.
#pragma once

#include "render/prompt_icons.h"
#include "runtime/controls.h"
#include "runtime/level_warp.h"
#include "runtime/options_menu.h"
#include "runtime/shell_overlay.h"
#include "runtime/web_moves.h"
#include "runtime/web_zip.h"

#include <array>
#include <cstdint>

namespace spider::spider1 {

// The current level name, beside the mode argument block at 0x800A5688.
inline constexpr uint32_t levelName = 0x800A568Cu;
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

// The gameplay frame's draw: FUN_8002BD5C walks the world and the object lists into the OT
// FUN_800612B8 cleared, then FUN_8007F930(ot, 0x1000) drops its empty entries. The draw buffer
// pointer [gp+0xCB4] alternates between two buffers whose OT pointer is at +0x70; DrawOTag starts
// at its last entry.
inline constexpr uint32_t renderWalk = 0x8002BD5Cu;
inline constexpr uint32_t orderingTableCompact = 0x8007F930u;
inline constexpr uint32_t orderingTableEntries = 0x1000u;
inline constexpr uint32_t drawBuffer = 0x800B54A8u;
inline constexpr uint32_t drawBufferOrderingTable = 0x70u;
inline constexpr uint32_t orderingTableHeadOffset = 0x3FFCu;

// The game camera (FUN_80071378, its update, runs inside Render_walk): Camera_buildView 0x800701F0
// derives the view the draw projects through from the eye (+0x4, 20.12) and the orientation
// quaternion +0x214 (x, y, z, w; 0x1000 = 1), which is the unshaken orientation +0x1E4 with the
// tick's shake composed onto it. Camera_create 0x8006F948 counts each new camera at 0x800B5830.
inline constexpr uint32_t cameraUpdate = 0x80071378u;
inline constexpr uint32_t cameraBuildView = 0x800701F0u;
inline constexpr uint32_t cameraEye = 0x4u;
inline constexpr uint32_t cameraOrientation = 0x1E4u;
inline constexpr uint32_t cameraShakenOrientation = 0x214u;
inline constexpr uint32_t camerasCreated = 0x800B5830u;
// Quat_slerp(from, to, t 0..0x1000, out) along the shorter arc, and Quat_multiply(out, a, b).
inline constexpr uint32_t quaternionSlerp = 0x8006CB24u;
inline constexpr uint32_t quaternionMultiply = 0x8006C3CCu;

// The object lists FUN_8002BD5C draws through FUN_80076480, in its order; the player's record
// (0x800B5268) heads its own. A record links the next at +0x1C, holds its position (20.12) at
// +0x4, its three 12-bit angles at +0x10, its model index at +0x16 and its model bank at +0x1B.
inline constexpr std::array<uint32_t, 9> objectLists{0x800B566Cu,
                                                     0x800B5394u,
                                                     0x800B5268u,
                                                     0x800B526Cu,
                                                     0x800B5398u,
                                                     0x800B5234u,
                                                     0x800B4E2Cu,
                                                     0x800B53A0u,
                                                     0x800B4E6Cu};
inline constexpr uint32_t objectNext = 0x1Cu;
inline constexpr uint32_t objectPosition = 0x4u;
inline constexpr uint32_t objectAngles = 0x10u;
inline constexpr uint32_t objectAngleZModel = 0x14u;
inline constexpr uint32_t objectBank = 0x18u;
// FUN_80010614(record): an articulated record's pose, one 0x18-byte entry per part (a rotation
// MATRIX's nine halfwords, then its translation's three at +0x12), for animation +0x126 at
// integer frame +0x124. The bank's part table is the word at 0x800A0914 + bank * 0x40 and
// FUN_80077198 draws as many parts as the halfword at +0x24 of that bank entry.
inline constexpr uint32_t poseFetch = 0x80010614u;
// A record whose flag halfword +0 has bit 4 set skips the fetch: its update leaves the pose at the
// pointer +0x180.
inline constexpr uint32_t objectFlags = 0x0u;
inline constexpr uint32_t objectFlagPosePrecomputed = 0x4u;
inline constexpr uint32_t objectPrecomputedPose = 0x180u;
// Bit 1 marks an articulated record (Model_drawArticulated 0x80077198), which is turned by the
// rotation MATRIX at +0x160 that its update left, not by its angles.
inline constexpr uint32_t objectFlagArticulated = 0x2u;
inline constexpr uint32_t objectTurn = 0x160u;
inline constexpr uint32_t objectAnimationFrame = 0x124u;
inline constexpr uint32_t objectAnimation = 0x126u;
inline constexpr uint32_t objectBankByte = 0x1Bu;
inline constexpr uint32_t bankPartTables = 0x800A0914u;
inline constexpr uint32_t bankStride = 0x40u;
inline constexpr uint32_t bankPartCount = 0x24u;
inline constexpr uint32_t posePartBytes = 0x18u;
// FUN_80077198 marks visible parts in two 32-bit masks.
inline constexpr uint32_t posePartLimit = 64u;
// Records a list holds at most; a longer walk is a broken link.
inline constexpr uint32_t objectListLimit = 1024u;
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
    .playerList = 0x800B5268u,
    .playerUpdate = 0x8003EC34u,
    .rayBegin = 0x80072CF4u,
    .rayCast = 0x80075310u,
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
    .rayBytes = 0x90u,
};

// Player_web 0x8004D518 and the pad's button setup; RE: spider-man-decomp docs/notes/web-moves.md.
inline constexpr WebMoves::Layout webMovesLayout{
    .playerWeb = 0x8004D518u,
    .playerList = webZipLayout.playerList,
    .demoPlayback = demoPlayback,
    .padRecord = webZipLayout.padRecord,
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
    .menuAdd = 0x80016B30u,
    .menuIsChosen = 0x80016C64u,
    .menuRowBytes = 0x1Cu,
    .pauseMenu = 0x800B49D8u,
    .restartText = 0x8009776Cu,
    .optionsText = 0x800B4B90u,
};
inline constexpr render::PromptIcons::Layout promptIconsLayout{.textures = 0x800A3A14u};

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
