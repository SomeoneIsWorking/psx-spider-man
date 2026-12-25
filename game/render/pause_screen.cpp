#include "render/pause_screen.h"

#include "core.h"
#include "r3000.h"
#include "render/screen_layout.h"
#include "render/screen_window.h"
#include "resumable_guest_call.h"

#include <cstdint>
#include <string_view>

namespace spider::render {
namespace {

constexpr int screenWidth = 0x200;

// The blended polygons the two drawers lay edge to edge, by GP0 command.
constexpr std::uint32_t flatTriangle = 0x22u;
constexpr std::uint32_t flatQuad = 0x2Au;
constexpr std::uint32_t gouraudTexturedQuad = 0x3Eu;

struct Corners {
  std::uint32_t count = 0;
  std::uint32_t stride = 0;
};

Corners corners(std::uint32_t command) {
  switch (command) {
  case flatTriangle:
    return {.count = 3u, .stride = 4u};
  case flatQuad:
    return {.count = 4u, .stride = 4u};
  case gouraudTexturedQuad:
    return {.count = 4u, .stride = 12u};
  default:
    return {};
  }
}

// Draws the original and moves its packets' vertices on the screen's sides to the canvas edges.
void drawToEdges(Core &core,
                 const ScreenLayout &layout,
                 std::uint32_t function,
                 std::string_view name) {
  const std::uint32_t first = core.mem_r32(layout.packetCursor);
  psx::cpu::callOriginalResumingToReturn(
      core, name, function, core.r[psx::cpu::kRa], psx::cpu::kDefaultCallTurns);
  const int margin = ScreenBounds::margin(core);
  if (margin == 0) {
    return;
  }
  const std::uint32_t end = core.mem_r32(layout.packetCursor);
  for (std::uint32_t packet = first; packet < end; packet += (core.mem_r8(packet + 3u) + 1u) * 4u) {
    const Corners shape = corners(core.mem_r8(packet + 7u));
    for (std::uint32_t corner = 0; corner < shape.count; ++corner) {
      const std::uint32_t x = packet + 8u + corner * shape.stride;
      const int place = static_cast<std::int16_t>(core.mem_r16(x));
      if (place == 0) {
        core.mem_w16(x, static_cast<std::uint16_t>(-margin));
      } else if (place == screenWidth) {
        core.mem_w16(x, static_cast<std::uint16_t>(screenWidth + margin));
      }
    }
  }
}

} // namespace

void PauseScreen::backing(Core &core, const ScreenLayout &layout) {
  drawToEdges(core, layout, layout.pauseBacking, "Spider pause backing");
}

void PauseScreen::menu(Core &core, const ScreenLayout &layout) {
  drawToEdges(core, layout, layout.pauseMenu, "Spider pause menu");
}

void PauseScreen::bar(Core &core, const ScreenLayout &layout) {
  drawToEdges(core, layout, layout.barDraw, "Spider button streak");
}

} // namespace spider::render
