#pragma once

#include "hud_anchor_packets.h"

#include <cstdint>

class Core;

namespace spider::render {

struct ScreenLayout;

// The play HUD at the edges of the wide picture. Hud_draw lays every piece out for 512 columns:
// the health bar, web cartridges and ammo count on the left, the compass and the boss bar on the
// right, the level timer in the middle. Each packet moves with the half it lies in; the timer's
// stay. Beside touch controls only the left half moves.
class HudEdges {
public:
  // A session that has one.
  class Owner {
  public:
    virtual HudEdges &hudEdges() = 0;

  protected:
    ~Owner() = default;
  };

  static void draw(Core &core, const ScreenLayout &layout);
  static void drawTimer(Core &core, const ScreenLayout &layout);

private:
  static HudEdges &of(Core &core);

  // What the timer drew in the Hud_draw now running.
  psx::present::HudElementPackets timer_;
};

} // namespace spider::render
