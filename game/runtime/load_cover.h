#pragma once

#include <config_var.h>
#include <cstdint>
#include <span>

class Core;

namespace spider {

// Loading removal: Screen_exitTint freezes the screen to grey and arms Cover_hold with a field
// countdown (0x1E005A, the VBlank callback runs it down); the mode handlers of main then spin on it
// (`do {} while (Cover_hold)`) before the level or shell load. The cover's fields pass unpresented.
class LoadCover {
public:
  // Instruction addresses, first and last; for a spin its lui and its bne: the loop is pure.
  struct Range {
    std::uint32_t first = 0;
    std::uint32_t last = 0;
  };
  struct Layout {
    std::uint32_t hold = 0;
    Range capture;
    std::span<const Range> spins;
    const psx::config::Var<bool> *setting = nullptr;
  };

  explicit constexpr LoadCover(const Layout &layout) : layout_(layout) {}

  [[nodiscard]] bool enabled() const;
  // The guest is at a Cover_hold spin with the countdown still running.
  [[nodiscard]] bool spinning(Core &core) const;
  // A field-wait or budget stop inside the capture: part of the cover.
  [[nodiscard]] bool inCapture(std::uint32_t guestPc) const;

private:
  Layout layout_;
};

} // namespace spider
