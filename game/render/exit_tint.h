#pragma once

class Core;

namespace spider::render {

struct ScreenLayout;

// The level-exit tint (Screen_exitTint, SM1 0x800604CC, EE 0x8006B058, the same instructions) reads
// the drawn buffer back a row at a time (StoreImage), makes each pixel blue-grey on the CPU and
// writes it back (LoadImage). Its row reads and writes are taken here: each read row becomes a
// psx::present::Recolour of the same map, done on the GPU at scale and into the 16:9 margins, and
// its write is dropped.
class ExitTint {
public:
  static void storeImage(Core &core, const ScreenLayout &layout);
  static void loadImage(Core &core, const ScreenLayout &layout);
};

} // namespace spider::render
