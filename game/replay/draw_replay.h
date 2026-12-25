// draw_replay.h — both games' in-betweens: the gameplay draw section replayed with the camera's
// view inputs, the object lists and the poses blended, sampled at Render_walk's entry once the
// frame's logic has run.
#pragma once

#include "replay/camera_blend.h"
#include "replay/clock_motion.h"
#include "replay/draw_section.h"
#include "replay/layout.h"
#include "replay/object_motion.h"
#include "replay/pose_blend.h"

#include "motion_set.h"
#include "replay_frame.h"

#include <array>

class Core;

namespace spider::replay {

class DrawReplay {
public:
  // A title session that carries the replay.
  class Owner {
  public:
    virtual DrawReplay &drawReplay() = 0;

  protected:
    Owner() = default;
    ~Owner() = default;
    Owner(const Owner &) = default;
    Owner &operator=(const Owner &) = default;
  };

  explicit DrawReplay(const Layout &layout);

  static void registerOverrides(Core &core);
  // The replay of the session `core` belongs to; aborts when it has none.
  static DrawReplay &of(Core &core);

  [[nodiscard]] psx::present::ReplayFrame &frame() {
    return frame_;
  }
  [[nodiscard]] PoseBlend &poses() {
    return poses_;
  }
  [[nodiscard]] CameraBlend &camera() {
    return camera_;
  }
  // Run end: the views and fetched poses built blended, and as the later tick.
  void report() const;

private:
  static void renderWalkOverride(Core *core);
  static void cameraUpdateOverride(Core *core);

  const Layout &layout_;
  PoseBlend poses_;
  CameraBlend camera_;
  DrawSection section_;
  ObjectMotion objects_;
  ClockMotion clock_;
  std::array<psx::present::MotionSource *, 2> sources_;
  psx::present::ReplayFrame frame_;
};

} // namespace spider::replay
