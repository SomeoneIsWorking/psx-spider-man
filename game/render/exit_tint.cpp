#include "render/exit_tint.h"

#include "core.h"
#include "frame_record.h"
#include "gpu_device.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/screen_layout.h"

#include <cstdint>

namespace spider::render {
namespace {

// Red and green (r + g + b) * 0x155 >> 11, blue (r + g + b) * 0x555 >> 12, over one shift.
constexpr std::uint16_t greyWeight = 0x2AAu;
constexpr std::uint16_t blueWeight = 0x555u;
constexpr std::uint8_t tintShift = 12u;

psx::present::Recolour rowRecolour(Core &core) {
  // libgpu RECT: x, y, w, h halfwords.
  const std::uint32_t rect = core.r[psx::cpu::kA0];
  return {.x = core.mem_r16s(rect),
          .y = core.mem_r16s(rect + 2u),
          .width = core.mem_r16s(rect + 4u),
          .height = core.mem_r16s(rect + 6u),
          .weights = {greyWeight,
                      greyWeight,
                      greyWeight,
                      greyWeight,
                      greyWeight,
                      greyWeight,
                      blueWeight,
                      blueWeight,
                      blueWeight},
          .shift = tintShift};
}

} // namespace

void ExitTint::storeImage(Core &core, const ScreenLayout &layout) {
  if (core.r[psx::cpu::kRa] != layout.exitTintRead) {
    (void)psx::cpu::callOriginalOrPropagate(core, layout.storeImage);
    return;
  }
  core.gpuDevice().recolour(rowRecolour(core));
  core.r[psx::cpu::kV0] = 0;
}

void ExitTint::loadImage(Core &core, const ScreenLayout &layout) {
  if (core.r[psx::cpu::kRa] != layout.exitTintWrite) {
    (void)psx::cpu::callOriginalOrPropagate(core, layout.loadImage);
    return;
  }
  core.r[psx::cpu::kV0] = 0;
}

} // namespace spider::render
