#pragma once

#include <cstdint>

class Core;

namespace spider {

// The overlay loader links a descriptor per loaded NAME.bin from a list head: +4 code base, +8 name
// hash, then the entry table; each title links the next descriptor at its own offset. The shell
// (shell.bin) holds the front end, the legal screen and the memory card screens; it is relocated
// wherever the heap puts it.
struct OverlayList {
  std::uint32_t head;
  std::uint32_t next;
};
inline constexpr std::uint32_t overlayBase = 4u;
inline constexpr std::uint32_t overlayHash = 8u;
inline constexpr std::uint32_t shellHash = 0xBA6D4D02u;

// The loaded shell's code base; 0 while it is not loaded.
std::uint32_t shellBase(Core &core, const OverlayList &list);

} // namespace spider
