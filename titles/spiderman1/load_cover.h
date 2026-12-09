#pragma once

#include <cstdint>

class Core;

namespace spider::spider1 {

// FUN_800604CC freezes the screen to grey and arms Cover_hold [0x800B5464] with a field countdown
// (0x1E005A, the VSync callback runs it down); the mode handlers of main then spin on it
// (`do {} while (Cover_hold)`) before the level or shell load, which itself takes no field.
inline constexpr std::uint32_t coverHold = 0x800B5464u;
inline constexpr std::uint32_t coverCaptureBegin = 0x800604CCu;
inline constexpr std::uint32_t coverCaptureEnd = 0x80060744u;
// The three spin loops (lui/lw/nop/bne, no side effect), as [first, last] instruction addresses.
inline constexpr std::uint32_t coverSpinBegin[] = {0x8002C3C0u, 0x8002C4B8u, 0x8002C694u};
inline constexpr std::uint32_t coverSpinLast[] = {0x8002C3CCu, 0x8002C4C4u, 0x8002C6A0u};

// Loading removal: the cover that hides the guest's own load passes its fields unpresented.
class LoadCover {
public:
  [[nodiscard]] static bool enabled();
  // The guest is at a Cover_hold spin with the countdown still running: its field passes with no
  // guest instructions run, as the loop body is pure.
  static bool spinning(Core &core);
  // A field-wait or budget stop inside the capture: part of the cover.
  static bool inCapture(std::uint32_t guestPc);
};

} // namespace spider::spider1
