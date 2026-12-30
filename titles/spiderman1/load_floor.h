#pragma once

#include "runtime/load_cover.h"

#include <cstdint>

class Core;

namespace spider::spider1 {

// Boot_init 0x8006BF9C polls Pad_read until 300 fields pass: a black floor under its loads.
inline constexpr std::uint32_t padRead = 0x8006B514u;
inline constexpr std::uint32_t bootLoadFloorReturn = 0x8006C304u;
// Two screens poll it the same way, with no wait, until a press or their field count: the comic
// cover before a chapter (0x800101CC, 300 fields) and main's marketing still (0x8002C74C, 1800).
inline constexpr std::uint32_t chapterCoverReturn = 0x80010210u;
inline constexpr std::uint32_t marketingStillReturn = 0x8002C754u;

// PSXPORT_SPIDER1_LOAD_REMOVAL: the level change's cover (FUN_800604CC captures it).
extern const LoadCover loadCover;

// A poll loop with no wait of its own passes one field per poll. The boot floor's fields are
// unpresented, so it never holds the picture; a screen's are shown.
class LoadFloor {
public:
  static void install(Core &core);
  // A turn that stopped at one of these polls.
  static bool polled(const Core &core, std::uint32_t guestPc);
  // The poll is the boot floor's and loading removal is on.
  static bool hidden(const Core &core);

private:
  static void readPad(Core *core);
};

} // namespace spider::spider1
