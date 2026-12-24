#pragma once

#include "hud_anchor_packets.h"

#include <cstdint>

class Core;

namespace spider::render {

struct ScreenLayout;

// The play HUD at the edges of the wide picture. Hud_draw lays every piece out for 512 columns:
// the health bar, web cartridges and ammo count on the left, the compass and the boss bar on the
// right, the level timer in the middle. Each packet moves with the half it lies in; the timer's
// stay. Beside touch controls the left half still goes out, the boss bar stays, and the compass
// moves in where the picture is too narrow to leave it clear of the buttons.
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
  static void drawCompass(Core &core, const ScreenLayout &layout);

private:
  static HudEdges &of(Core &core);

  // What the timer and the compass drew in the Hud_draw now running.
  psx::present::HudElementPackets timer_;
  psx::present::HudElementPackets compass_;
};

} // namespace spider::render
