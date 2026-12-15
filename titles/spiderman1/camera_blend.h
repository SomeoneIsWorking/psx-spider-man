// camera_blend.h — the game camera in a Spider-Man 1 in-between. Its update runs inside
// Render_walk, so a replay rebuilds the later tick's view; Camera_buildView instead takes the eye
// and unshaken orientation t of the way from the last real draw's, with the replayed tick's shake
// composed on top.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

class Core;

namespace spider::spider1 {

class CameraBlend {
public:
  static void registerOverrides(Core &core);
  // Run end: views built blended, and built as the later tick because the camera was new.
  void report() const;

private:
  struct View {
    std::uint32_t record = 0;
    std::uint32_t created = 0;
    std::array<std::uint32_t, 3> eye{};
    std::array<std::uint32_t, 4> orientation{};
  };

  static void buildViewOverride(Core *core);
  static View read(Core &core, std::uint32_t record);
  void buildView(Core &core, std::optional<float> replaying);
  static void blend(Core &core, const View &earlier, const View &now, float t);

  std::optional<View> drawn_;
  std::uint64_t blended_ = 0;
  std::uint64_t unpaired_ = 0;
};

} // namespace spider::spider1
