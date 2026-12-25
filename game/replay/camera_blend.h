// camera_blend.h — the game camera in an in-between. Its update runs inside
// Render_walk, so a replay rebuilds the later tick's view; Camera_buildView instead takes the eye
// and unshaken orientation t of the way from the last real draw's, with the replayed tick's shake
// composed on top.
#pragma once

#include "replay/layout.h"

#include <array>
#include <cstdint>
#include <optional>

class Core;

namespace spider::replay {

class CameraBlend {
public:
  explicit CameraBlend(const Layout &layout) : layout_(layout) {}

  static void buildViewOverride(Core *core);
  // Run end: views built blended, and built as the later tick because the camera was new or cut.
  void report() const;
  // Whether the view the running replay built last is the later tick's own: a new camera or a cut.
  [[nodiscard]] bool held() const {
    return held_;
  }

private:
  struct View {
    std::uint32_t record = 0;
    std::uint32_t created = 0;
    bool placed = false; // by a scripted mode, not from the followed point
    std::array<std::uint32_t, 3> eye{};
    std::array<std::uint32_t, 4> orientation{};
  };

  [[nodiscard]] View read(Core &core, std::uint32_t record) const;
  // Whether `now` continues the last real draw's view. The update eases the orientation on from
  // where that draw left it, so one that began elsewhere was set: the game's own cut
  // (Camera_moveTo's snap, a restored camera). The eye goes at once to the followed point when a
  // script lets the camera go, and to a scripted place that no time was given to ease to.
  [[nodiscard]] bool follows(Core &core, const View &now) const;
  void buildView(Core &core, std::optional<float> replaying);
  void blend(Core &core, const View &earlier, const View &now, float t) const;

  const Layout &layout_;
  std::optional<View> drawn_;
  bool held_ = false;
  std::uint64_t blended_ = 0;
  std::uint64_t unpaired_ = 0;
};

} // namespace spider::replay
