#pragma once

class Core;

namespace spider::render {

struct ScreenLayout;

// The spider iris of a level transition (SM1 0x80060CF8, EE 0x8006B888, the same instructions).
// While its radius is below 0x100 it links four black F4 panels round the hole from the packet
// cursor, 0x18 bytes each: left x 0..256-r, right 512..256+r, then top and bottom between them.
// At 16:9 the left and right panels' outer edges move to the canvas edges, so the margins close
// with the picture. From 0x100 the game links none, as the ring reaches the 4:3 edges by itself;
// two more panels then cover the margins outside the ring until it has passed the canvas edges.
class IrisWipe {
public:
  static void draw(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
