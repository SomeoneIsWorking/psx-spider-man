#include "render/hud_edges.h"

#include "core.h"
#include "game.h"
#include "r3000.h"
#include "render/screen_layout.h"
#include "resumable_guest_call.h"
#ifdef PSXPORT_SDL
#include "touch_pad.h"
#endif

#include <algorithm>
#include <cstdlib>
#include <lucent/log.h>
#include <string_view>

namespace spider::render {
namespace {

using psx::present::HudElementPackets;

constexpr int screenCentre = 0x100;
constexpr int screenColumns = 0x200;
// How far in from the picture's right side Punch reaches (touchControls), with a gap: 124 of the
// screen's 240 lines. A 4:3 picture is 320 lines wide.
constexpr int buttonReach = 124 * screenColumns / 320;

bool touchShown([[maybe_unused]] Core &core) {
#ifdef PSXPORT_SDL
  return core.game->hostInput.touchPad().visible();
#else
  return false;
#endif
}

// The guest's own drawing of one piece, and the packets it left.
HudElementPackets
drawPiece(Core &core, const ScreenLayout &layout, std::uint32_t function, std::string_view name) {
  const std::uint32_t first = core.mem_r32(layout.packetCursor);
  psx::cpu::callOriginalResumingToReturn(
      core, name, function, core.r[psx::cpu::kRa], psx::cpu::kDefaultCallTurns);
  return {.first = first, .end = core.mem_r32(layout.packetCursor)};
}

bool holds(const HudElementPackets &piece, std::uint32_t packet) {
  return packet >= piece.first && packet < piece.end;
}

// The compass moved left until the buttons leave it clear; not at all where the picture's margin
// already does.
void clearOfButtons(Core &core, std::uint32_t walkRoot, const HudElementPackets &compass) {
  psx::present::HudColumns columns;
  for (std::uint32_t packet = compass.first; packet < compass.end;
       packet += (core.mem_r8(packet + 3u) + 1u) * 4u) {
    columns.include(core, packet);
  }
  if (columns.covered.empty()) {
    return;
  }
  const int pictureRight = screenColumns + psx::present::frameWindows(core).drawn.right;
  const int dx = std::min(0, pictureRight - buttonReach - columns.covered.right);
  psx::present::moveHudElement(core, walkRoot, compass, dx);
}

} // namespace

HudEdges &HudEdges::of(Core &core) {
  auto *found =
      core.game != nullptr ? dynamic_cast<Owner *>(core.game->sessionState.get()) : nullptr;
  if (found == nullptr) {
    lucent::error("hud", "the HUD was drawn on a Core whose session has no HudEdges");
    std::abort();
  }
  return found->hudEdges();
}

void HudEdges::drawTimer(Core &core, const ScreenLayout &layout) {
  of(core).timer_ = drawPiece(core, layout, layout.hudTimer, "Spider HUD timer");
}

void HudEdges::drawCompass(Core &core, const ScreenLayout &layout) {
  of(core).compass_ = drawPiece(core, layout, layout.hudCompass, "Spider HUD compass");
}

void HudEdges::draw(Core &core, const ScreenLayout &layout) {
  HudEdges &hud = of(core);
  hud.timer_ = {};
  hud.compass_ = {};
  const HudElementPackets all = drawPiece(core, layout, layout.hudDraw, "Spider HUD");
  const std::uint32_t walkRoot =
      core.mem_r32(core.mem_r32(layout.drawBuffer) + drawBufferOrderingTable) + orderingTableHead;
  const bool besideTouch = touchShown(core);
  for (std::uint32_t from = all.first; from < all.end;) {
    const std::uint32_t next = from + (core.mem_r8(from + 3u) + 1u) * 4u;
    const bool ownPlace = holds(hud.timer_, from) || (besideTouch && holds(hud.compass_, from));
    if (!ownPlace) {
      // The health bar, web cartridges and ammo count are the only pieces on the left, at the top.
      psx::present::anchorHudElement(
          core, walkRoot, {.first = from, .end = next}, screenCentre, psx::present::HudRow::Top);
    }
    from = next;
  }
  if (besideTouch) {
    clearOfButtons(core, walkRoot, hud.compass_);
  }
}

} // namespace spider::render
