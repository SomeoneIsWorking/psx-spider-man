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
// The radius is in 1/16 of the half width; the panels are linked below a full-screen hole.
constexpr int openRadius = 0x1000;
// x of a panel's vertices 0 and 2, its outer edge.
constexpr std::uint32_t outerX0 = 8u;
constexpr std::uint32_t outerX2 = 0x10u;

void moveOuterEdge(Core &core, std::uint32_t panel, int x) {
  core.mem_w16(panel + outerX0, static_cast<std::uint16_t>(x));
  core.mem_w16(panel + outerX2, static_cast<std::uint16_t>(x));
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
  // No panels when the hole covers the screen or the packet buffer had no room.
  if (margin == 0 || radius * 16 >= openRadius ||
      core.mem_r32(layout.packetCursor) - first < panels * panelBytes) {
    return;
  }
  moveOuterEdge(core, first, -margin);
  moveOuterEdge(core, first + panelBytes, screenWidth + margin);
}

} // namespace spider::render
