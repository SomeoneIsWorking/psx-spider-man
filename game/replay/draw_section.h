// draw_section.h — the gameplay draw section: Render_walk's walk into the cleared OT, then its
// compaction.
#pragma once

#include "replay/layout.h"
#include "replay/pose_blend.h"

#include "replay_frame.h"

#include <array>
#include <cstdint>
#include <optional>

class Core;

namespace spider::replay {

class DrawSection final : public psx::present::ReplaySection {
public:
  DrawSection(const Layout &layout, PoseBlend &poses) : layout_(layout), poses_(poses) {}

  [[nodiscard]] std::optional<std::uint32_t> draw(Core &core,
                                                  psx::present::GuestRedraw &redraw) const override;
  [[nodiscard]] bool linked(std::uint32_t head) const override;
  // The gameplay loop waits for its fields between the draw and the submit.
  [[nodiscard]] bool submitsAfterWait() const override {
    return true;
  }

private:
  const Layout &layout_;
  PoseBlend &poses_;
  // The two draw buffers' OT heads, as the section last linked them.
  mutable std::array<std::uint32_t, 2> heads_{};
};

} // namespace spider::replay
