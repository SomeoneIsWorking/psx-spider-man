#include "render/screen_copy.h"

#include "core.h"
#include "gpu_device.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/screen_layout.h"
#include "render/screen_window.h"

#include <cstdint>

namespace spider::render {
namespace {

constexpr std::uint32_t screenWidth = 0x200u;
constexpr std::uint32_t screenHeight = 0xF0u;
constexpr std::uint32_t bufferRows = 0x100u;
constexpr std::uint32_t pageTexels = 0x100u;

constexpr std::uint32_t fill = 0x02000000u;
constexpr std::uint32_t rawTexturedRectangle = 0x65000000u;
// Direct-colour texels, drawing allowed in the displayed area.
constexpr std::uint32_t drawMode = 0xE1000500u;
constexpr std::uint32_t drawAreaFirst = 0xE3000000u;
constexpr std::uint32_t drawAreaLast = 0xE4000000u;
constexpr std::uint32_t drawOffset = 0xE5000000u;

} // namespace

void ScreenCopy::moveImage(Core &core, const ScreenLayout &layout) {
  // MoveImage(RECT *, x, y).
  const std::uint32_t rect = core.r[psx::cpu::kA0];
  const std::uint32_t sourceY = core.mem_r16(rect + 2u);
  const std::uint32_t targetX = core.r[psx::cpu::kA1];
  const std::uint32_t targetY = core.r[psx::cpu::kA2];
  const std::uint32_t height = core.mem_r16(rect + 6u);
  const auto buffer = [](std::uint32_t y) {
    return y == 0u || y == bufferRows;
  };
  const bool wholeScreen = core.mem_r16(rect) == 0u && core.mem_r16(rect + 4u) == screenWidth &&
                           height >= screenHeight && height <= bufferRows && targetX == 0u &&
                           buffer(sourceY) && buffer(targetY) && sourceY != targetY;
  if (!wholeScreen || ScreenBounds::margin(core) == 0) {
    (void)psx::cpu::callOriginalOrPropagate(core, layout.moveImage);
    return;
  }
  psx::gpu::GpuDevice &gpu = core.gpuDevice();
  // A black texel is not drawn, so the target is black first.
  gpu.gp0(fill);
  gpu.gp0(targetY << 16u);
  gpu.gp0(height << 16u | screenWidth);
  // The next submit's PutDrawEnv sets all of these again.
  gpu.gp0(drawAreaFirst | targetY << 10u);
  gpu.gp0(drawAreaLast | (targetY + screenHeight - 1u) << 10u | (screenWidth - 1u));
  gpu.gp0(drawOffset | targetY << 11u);
  for (std::uint32_t x = 0u; x < screenWidth; x += pageTexels) {
    gpu.gp0(drawMode | (sourceY / bufferRows) << 4u | x / 64u);
    gpu.gp0(rawTexturedRectangle);
    gpu.gp0(x);
    gpu.gp0(0u);
    gpu.gp0(screenHeight << 16u | pageTexels);
  }
  core.r[psx::cpu::kV0] = 0;
}

} // namespace spider::render
