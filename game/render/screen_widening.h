#pragma once

#include "native_function.h"
#include "render/exit_tint.h"
#include "render/face_writer.h"
#include "render/iris_wipe.h"
#include "render/screen_cull.h"
#include "render/screen_layout.h"
#include "render/split_grid.h"
#include "render/view_publish.h"

class Core;

namespace spider::render {

// The one entry both titles take to widen their view and culls at 16:9: View_publish's side
// planes, the cull passes, the flagged face writer, the subdivision grid seals and the transition
// iris, all against ScreenBounds, and the level-exit tint over the whole canvas, at the addresses
// the title's layout names.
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
                .sealTriangleGrid = &bound<layout, &SplitGrid::triangle>,
                .sealQuadGrid = &bound<layout, &SplitGrid::quad>,
                .irisDraw = &bound<layout, &IrisWipe::draw>,
                .storeImage = &bound<layout, &ExitTint::storeImage>,
                .loadImage = &bound<layout, &ExitTint::loadImage>,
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
    psx::cpu::NativeFunction sealTriangleGrid;
    psx::cpu::NativeFunction sealQuadGrid;
    psx::cpu::NativeFunction irisDraw;
    psx::cpu::NativeFunction storeImage;
    psx::cpu::NativeFunction loadImage;
  };
  static void install(Core &core, const ScreenLayout &layout, const Handlers &handlers);
};

} // namespace spider::render
