#pragma once

#include <cstdint>

class Core;

namespace spider::spider1 {

// Overlay_load 0x8001B990 links a descriptor per loaded NAME.bin at [gp+0x5C8]: +4 code base, +8
// name hash (FUN_8005F180), +0x2C next. The shell (shell.bin) holds the front end, the legal screen
// and the memory card screens; it is relocated wherever the heap puts it.
inline constexpr std::uint32_t overlayList = 0x800B4DBCu;
inline constexpr std::uint32_t overlayBase = 4u;
inline constexpr std::uint32_t overlayHash = 8u;
inline constexpr std::uint32_t overlayNext = 0x2Cu;
inline constexpr std::uint32_t shellHash = 0xBA6D4D02u;

// The loaded shell's code base; 0 while it is not loaded.
std::uint32_t shellBase(Core &core);

} // namespace spider::spider1
