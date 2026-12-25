#pragma once

#include "native_function.h"
#include "render/exit_tint.h"
#include "render/face_clip.h"
#include "render/face_writer.h"
#include "render/hud_edges.h"
#include "render/iris_wipe.h"
#include "render/pause_screen.h"
#include "render/screen_copy.h"
#include "render/screen_cull.h"
#include "render/screen_layout.h"
#include "render/split_grid.h"
#include "render/view_publish.h"

class Core;

namespace spider::render {

// The one entry both titles take to widen their view and culls at 16:9: View_publish's side
// planes, the cull passes, the near faces' cut, the flagged face writer, the subdivision grid seals
// and the transition iris, all against ScreenBounds, the level-exit tint, a copy of the whole
// screen and the pause screen's backing over the whole canvas, and the HUD at its edges, at the
// addresses the title's layout names.
class ScreenWidening {
public:
  template <const ScreenLayout &layout> static void install(Core &core) {
    install(core,
            layout,
            {
                .viewPublish = &bound<layout, &ViewPublish::publish>,
                .projectPlain = &bound<layout, &ScreenCull::plain>,
                .projectPacked12 = &bound<layout, &ScreenCull::packed12>,
                .projectPacked16 = &bound<layout, &ScreenCull::packed16>,
                .projectUntranslated = &bound<layout, &ScreenCull::untranslated>,
                .clipOutcodes = &bound<layout, &ScreenCull::clip>,
                .projectFlaggedOffset = &bound<layout, &ScreenCull::flaggedOffset>,
                .projectFlagged12 = &bound<layout, &ScreenCull::flagged12>,
                .projectFlagged16 = &bound<layout, &ScreenCull::flagged16>,
                .writeFlaggedFaces = &bound<layout, &FaceWriter::write>,
                .clipFaces = &bound<layout, &FaceClip::write>,
                .fillFirstHalf = &bound<layout, &SplitGrid::fillFirst>,
                .fillSecondHalf = &bound<layout, &SplitGrid::fillSecond>,
                .sealTriangleGrid = &bound<layout, &SplitGrid::triangle>,
                .sealQuadGrid = &bound<layout, &SplitGrid::quad>,
                .irisDraw = &bound<layout, &IrisWipe::draw>,
                .storeImage = &bound<layout, &ExitTint::storeImage>,
                .loadImage = &bound<layout, &ExitTint::loadImage>,
                .hudDraw = &bound<layout, &HudEdges::draw>,
                .hudTimer = &bound<layout, &HudEdges::drawTimer>,
                .hudCompass = &bound<layout, &HudEdges::drawCompass>,
                .pauseBacking = &bound<layout, &PauseScreen::backing>,
                .pauseMenu = &bound<layout, &PauseScreen::menu>,
                .barDraw = &bound<layout, &PauseScreen::bar>,
                .moveImage = &bound<layout, &ScreenCopy::moveImage>,
            });
  }

private:
  struct Handlers {
    psx::cpu::NativeFunction viewPublish;
    psx::cpu::NativeFunction projectPlain;
    psx::cpu::NativeFunction projectPacked12;
    psx::cpu::NativeFunction projectPacked16;
    psx::cpu::NativeFunction projectUntranslated;
    psx::cpu::NativeFunction clipOutcodes;
    psx::cpu::NativeFunction projectFlaggedOffset;
    psx::cpu::NativeFunction projectFlagged12;
    psx::cpu::NativeFunction projectFlagged16;
    psx::cpu::NativeFunction writeFlaggedFaces;
    psx::cpu::NativeFunction clipFaces;
    psx::cpu::NativeFunction fillFirstHalf;
    psx::cpu::NativeFunction fillSecondHalf;
    psx::cpu::NativeFunction sealTriangleGrid;
    psx::cpu::NativeFunction sealQuadGrid;
    psx::cpu::NativeFunction irisDraw;
    psx::cpu::NativeFunction storeImage;
    psx::cpu::NativeFunction loadImage;
    psx::cpu::NativeFunction hudDraw;
    psx::cpu::NativeFunction hudTimer;
    psx::cpu::NativeFunction hudCompass;
    psx::cpu::NativeFunction pauseBacking;
    psx::cpu::NativeFunction pauseMenu;
    psx::cpu::NativeFunction barDraw;
    psx::cpu::NativeFunction moveImage;
  };
  static void install(Core &core, const ScreenLayout &layout, const Handlers &handlers);
};

} // namespace spider::render
