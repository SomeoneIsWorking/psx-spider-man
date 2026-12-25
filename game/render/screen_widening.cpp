#include "render/screen_widening.h"

#include "core.h"
#include "depth_test.h"
#include "native_dispatch.h"

namespace spider::render {

void ScreenWidening::install(Core &core, const ScreenLayout &layout, const Handlers &handlers) {
  using psx::cpu::installNativeOverride;
  installNativeOverride(core, layout.viewPublish, "Spider View_publish", handlers.viewPublish);
  installNativeOverride(core, layout.projectPlain, "Spider project plain", handlers.projectPlain);
  installNativeOverride(
      core, layout.projectPacked12, "Spider project packed 12.4", handlers.projectPacked12);
  installNativeOverride(
      core, layout.projectPacked16, "Spider project packed 16", handlers.projectPacked16);
  installNativeOverride(core,
                        layout.projectUntranslated,
                        "Spider project untranslated",
                        handlers.projectUntranslated);
  installNativeOverride(core, layout.clipOutcodes, "Spider Clip_outcodes", handlers.clipOutcodes);
  installNativeOverride(core,
                        layout.projectFlaggedOffset,
                        "Spider project flagged offset",
                        handlers.projectFlaggedOffset);
  installNativeOverride(
      core, layout.projectFlagged12, "Spider project flagged 12.4", handlers.projectFlagged12);
  installNativeOverride(
      core, layout.projectFlagged16, "Spider project flagged 16", handlers.projectFlagged16);
  installNativeOverride(
      core, layout.writeFlaggedFaces, "Spider flagged face writer", handlers.writeFlaggedFaces);
  installNativeOverride(core, layout.clipFaces, "Spider face clip", handlers.clipFaces);
  installNativeOverride(
      core, layout.fillFirstHalf, "Spider split grid first half", handlers.fillFirstHalf);
  installNativeOverride(
      core, layout.fillSecondHalf, "Spider split grid second half", handlers.fillSecondHalf);
  installNativeOverride(
      core, layout.sealTriangleGrid, "Spider split triangle grid", handlers.sealTriangleGrid);
  installNativeOverride(core, layout.sealQuadGrid, "Spider split quad grid", handlers.sealQuadGrid);
  installNativeOverride(core, layout.irisDraw, "Spider transition iris", handlers.irisDraw);
  installNativeOverride(core, layout.storeImage, "Spider exit tint row read", handlers.storeImage);
  installNativeOverride(core, layout.loadImage, "Spider exit tint row write", handlers.loadImage);
  installNativeOverride(core, layout.hudDraw, "Spider HUD", handlers.hudDraw);
  installNativeOverride(core, layout.hudTimer, "Spider HUD timer", handlers.hudTimer);
  installNativeOverride(core, layout.hudCompass, "Spider HUD compass", handlers.hudCompass);
  installNativeOverride(core, layout.pauseBacking, "Spider pause backing", handlers.pauseBacking);
  installNativeOverride(core, layout.pauseMenu, "Spider pause menu", handlers.pauseMenu);
  installNativeOverride(core, layout.barDraw, "Spider button streak", handlers.barDraw);
  installNativeOverride(core, layout.moveImage, "Spider screen copy", handlers.moveImage);
  // Every face of the packed lists is sorted alone by its depth: the world and the articulated
  // models, whose faces keep these sites through the guest face writer. The flagged face writer
  // stores its faces' vertices itself.
  for (const std::uint32_t entry :
       {layout.projectPacked12, layout.projectPacked16, layout.writeFlaggedFaces}) {
    core.depthTest.mark(entry, psx::present::DepthOrder::Polygon, slotViewUnits);
  }
}

} // namespace spider::render
