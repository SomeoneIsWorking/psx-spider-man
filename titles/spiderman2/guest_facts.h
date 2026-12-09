#pragma once

#include "runtime/level_warp.h"
#include "runtime/shell_overlay.h"
#include "stock_pad_buffers.h"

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
// record 0x800B3180). Its frame wait is the leaf field spin FUN_80069154(1) called at 0x80031E8C,
// before DrawSync(1) and submitFrame.
inline constexpr std::uint32_t fieldSpin = 0x80069154u;
inline constexpr std::uint32_t fieldSpinEnd = 0x80069188u;
inline constexpr std::uint32_t gameLoopFrameWaitReturn = 0x80031E94u;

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

} // namespace spider::enterelectro
