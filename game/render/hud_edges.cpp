#include "render/hud_edges.h"

#include "core.h"
#include "game.h"
#include "r3000.h"
#include "render/screen_layout.h"
#include "resumable_guest_call.h"

#include <cstdlib>
#include <lucent/log.h>

namespace spider::render {
namespace {

using psx::present::HudElementPackets;

constexpr int screenCentre = 0x100;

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
  const std::uint32_t first = core.mem_r32(layout.packetCursor);
  psx::cpu::callOriginalResumingToReturn(core,
                                         "Spider HUD timer",
                                         layout.hudTimer,
                                         core.r[psx::cpu::kRa],
                                         psx::cpu::kDefaultCallTurns);
  of(core).timer_ = {.first = first, .end = core.mem_r32(layout.packetCursor)};
}

void HudEdges::draw(Core &core, const ScreenLayout &layout) {
  HudElementPackets &timer = of(core).timer_;
  const std::uint32_t first = core.mem_r32(layout.packetCursor);
  timer = {.first = first, .end = first};
  psx::cpu::callOriginalResumingToReturn(
      core, "Spider HUD", layout.hudDraw, core.r[psx::cpu::kRa], psx::cpu::kDefaultCallTurns);
  const std::uint32_t walkRoot =
      core.mem_r32(core.mem_r32(layout.drawBuffer) + drawBufferOrderingTable) + orderingTableHead;
  const auto anchor = [&](std::uint32_t from, std::uint32_t end) {
    // The health bar, web cartridges and ammo count are the only pieces on the left, at the top.
    constexpr auto row = psx::present::HudRow::Top;
    while (from < end) {
      const std::uint32_t next = from + (core.mem_r8(from + 3u) + 1u) * 4u;
      psx::present::anchorHudElement(
          core, walkRoot, {.first = from, .end = next}, screenCentre, row);
      from = next;
    }
  };
  anchor(first, timer.first);
  anchor(timer.end, core.mem_r32(layout.packetCursor));
}

} // namespace spider::render
