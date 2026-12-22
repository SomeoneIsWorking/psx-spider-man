#include "render/iris_wipe.h"

#include "core.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/screen_layout.h"
#include "render/screen_window.h"

namespace spider::render {
namespace {

constexpr std::uint32_t panelBytes = 0x18u;
constexpr std::uint32_t panels = 4u;
constexpr int screenWidth = 0x200;
constexpr int screenHeight = 0xF0;
// The ring spans the screen's centre plus and minus the radius. From this radius it reaches both
// screen edges by itself and the game links no panels.
constexpr int openRadius = screenWidth / 2;
constexpr std::uint32_t linkMask = 0xFFFFFFu;
// One flat black quad: five words.
constexpr std::uint32_t blackQuadTag = 0x05000000u;
constexpr std::uint32_t blackQuadCommand = 0x28000000u;
// x of a panel's vertices 0 and 2, its outer edge.
constexpr std::uint32_t outerX0 = 8u;
constexpr std::uint32_t outerX2 = 0x10u;

void moveOuterEdge(Core &core, std::uint32_t panel, int x) {
  core.mem_w16(panel + outerX0, static_cast<std::uint16_t>(x));
  core.mem_w16(panel + outerX2, static_cast<std::uint16_t>(x));
}

// A panel as the game builds its own, over [left, right) and the whole height.
void linkPanel(Core &core, const ScreenLayout &layout, int left, int right) {
  const std::uint32_t panel = core.mem_r32(layout.packetCursor);
  if (panel + panelBytes >= core.mem_r32(layout.packetEnd)) {
    return;
  }
  core.mem_w32(layout.packetCursor, panel + panelBytes);
  // The iris is linked into the table's first entry.
  const std::uint32_t entry =
      core.mem_r32(core.mem_r32(layout.drawBuffer) + drawBufferOrderingTable);
  const std::uint32_t head = core.mem_r32(entry);
  core.mem_w32(panel, blackQuadTag | (head & linkMask));
  core.mem_w32(panel + 4u, blackQuadCommand);
  const auto corner = [&](std::uint32_t offset, int x, int y) {
    core.mem_w16(panel + offset, static_cast<std::uint16_t>(x));
    core.mem_w16(panel + offset + 2u, static_cast<std::uint16_t>(y));
  };
  corner(0x8u, left, 0);
  corner(0xCu, right, 0);
  corner(0x10u, left, screenHeight);
  corner(0x14u, right, screenHeight);
  core.mem_w32(entry, (head & ~linkMask) | (panel & linkMask));
}

} // namespace

void IrisWipe::draw(Core &core, const ScreenLayout &layout) {
  const auto radius =
      static_cast<std::int32_t>(core.mem_r32(core.r[psx::cpu::kGp] + layout.irisRadius));
  const std::uint32_t first = core.mem_r32(layout.packetCursor);
  if (!psx::cpu::callOriginalOrPropagate(core, layout.irisDraw)) {
    return;
  }
  const int margin = ScreenBounds::margin(core);
  // Nothing linked: the packet buffer had no room.
  if (margin == 0 || core.mem_r32(layout.packetCursor) - first < panels * panelBytes) {
    return;
  }
  if (radius >= openRadius) {
    // The ring still ends inside the margins.
    if (radius - openRadius < margin) {
      linkPanel(core, layout, -margin, openRadius - radius);
      linkPanel(core, layout, openRadius + radius, screenWidth + margin);
    }
    return;
  }
  moveOuterEdge(core, first, -margin);
  moveOuterEdge(core, first + panelBytes, screenWidth + margin);
}

} // namespace spider::render
