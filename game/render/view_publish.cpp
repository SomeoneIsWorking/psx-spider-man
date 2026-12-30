#include "render/view_publish.h"

#include "core.h"
#include "guest_call.h"
#include "r3000.h"
#include "render/screen_window.h"
#include "resumable_guest_call.h"

#include <array>

namespace spider::render {
namespace {

constexpr std::string_view owner = "Spider View_publish";

// View_publish's words, as offsets into its gp-relative block (ScreenLayout::viewWords).
namespace word {
constexpr std::uint32_t fieldChanges = 0x0u;
constexpr std::uint32_t fieldCounterPrevious = 0x4u;
constexpr std::uint32_t far = 0x1Cu;
constexpr std::uint32_t farRampValue = 0x20u;
constexpr std::uint32_t farRamp = 0x28u;
constexpr std::uint32_t farRampStep = 0x2Cu;
constexpr std::uint32_t farStep = 0x30u;
constexpr std::uint32_t window = 0x3Cu;
constexpr std::uint32_t camera = 0x40u;
constexpr std::uint32_t cameraNegated = 0x44u;
constexpr std::uint32_t eyeHeight = 0x4Au;
constexpr std::uint32_t areaWidth = 0x4Cu;
constexpr std::uint32_t areaHeight = 0x50u;
constexpr std::uint32_t verticalScale = 0x54u;
constexpr std::uint32_t horizontalScale = 0x58u;
constexpr std::uint32_t orderingEntry = 0x68u;
constexpr std::uint32_t fieldCounterLast = 0x78u;
} // namespace word

constexpr std::uint32_t rotatedPlanes = 0x50u;
constexpr std::uint32_t rotatedPlanesSecond = 0x70u;

constexpr std::uint32_t mvmvaRotate = 0x4A486012u;
constexpr std::uint32_t frameSize = 0x38u;
constexpr std::uint32_t rectOffset = 0x10u;

void writePlane(
    Core &core, const ScreenLayout &layout, std::uint32_t index, int nx, int ny, int nz, int d) {
  const std::uint32_t plane = layout.planes + index * 8u;
  core.mem_w16(plane, static_cast<std::uint16_t>(nx));
  core.mem_w16(plane + 2u, static_cast<std::uint16_t>(ny));
  core.mem_w16(plane + 4u, static_cast<std::uint16_t>(nz));
  core.mem_w16(plane + 6u, static_cast<std::uint16_t>(d));
}

std::uint32_t root(Core &core, const ScreenLayout &layout, std::uint32_t value) {
  return psx::cpu::callGuestNowResult(core, owner, layout.squareRoot, value);
}

} // namespace

void ViewPublish::publish(Core &core, const ScreenLayout &layout) {
  const std::uint32_t camera = core.r[psx::cpu::kA0];
  const std::uint32_t window = core.r[psx::cpu::kA1];
  const std::uint32_t orderingEntry = core.r[psx::cpu::kA2];
  const std::uint32_t words = core.r[psx::cpu::kGp] + layout.viewWords;
  const std::uint32_t ra = core.r[psx::cpu::kRa];
  const std::uint32_t sp = core.r[psx::cpu::kSp] - frameSize;
  core.r[psx::cpu::kSp] = sp;

  const std::uint32_t counter = core.mem_r32(layout.fieldCounter);
  const std::uint32_t last = core.mem_r32(words + word::fieldCounterLast);
  core.mem_w32(words + word::fieldCounterPrevious, last);
  core.mem_w32(words + word::fieldCounterLast, counter);
  if (last != counter) {
    core.mem_w32(words + word::fieldChanges, core.mem_r32(words + word::fieldChanges) + 1u);
  }
  const auto ramp = static_cast<std::int32_t>(core.mem_r32(words + word::farRamp));
  if (ramp > 0) {
    core.mem_w32(words + word::farRamp, static_cast<std::uint32_t>(ramp - 1));
    core.mem_w32(words + word::farRampValue,
                 core.mem_r32(words + word::farRampValue) +
                     core.mem_r32(words + word::farRampStep));
    core.mem_w32(words + word::far,
                 core.mem_r32(words + word::far) + core.mem_r32(words + word::farStep));
  }

  // Retail cuts near faces only in some levels; elsewhere one reaching behind the eye is torn.
  core.mem_w32(layout.clipsFaces, 1u);

  // The draw area packet, linked at the OT entry.
  const std::uint32_t packet = core.mem_r32(layout.packetCursor);
  const std::uint32_t rect = sp + rectOffset;
  core.mem_w32(words + word::camera, camera);
  core.mem_w32(words + word::window, window);
  core.mem_w32(words + word::orderingEntry, orderingEntry);
  core.mem_w16(rect, 0u);
  core.mem_w16(window + 10u, core.mem_r16(words + word::far));
  core.mem_w16(rect + 2u, core.mem_r16(core.mem_r32(layout.drawBuffer) + 2u));
  core.mem_w16(rect + 4u, core.mem_r16(words + word::areaWidth));
  core.mem_w16(rect + 6u, core.mem_r16(words + word::areaHeight));
  psx::cpu::callGuestNow(core, owner, layout.setDrawArea, packet, rect);
  const std::uint32_t entry = core.mem_r32(words + word::orderingEntry);
  core.mem_w32(packet, (core.mem_r32(packet) & 0xFF000000u) | (core.mem_r32(entry) & 0x00FFFFFFu));
  core.mem_w32(entry, (core.mem_r32(entry) & 0xFF000000u) | (packet & 0x00FFFFFFu));

  // H, OFX and OFY from the retail window.
  const std::uint32_t right = core.mem_r16(window);
  const std::uint32_t bottom = core.mem_r16(window + 2u);
  const std::uint32_t left = core.mem_r16(window + 4u);
  const std::uint32_t top = core.mem_r16(window + 6u);
  const std::uint32_t width = right - left;
  const auto horizontalScale =
      static_cast<std::int32_t>(core.mem_r32(words + word::horizontalScale));
  const auto lens = static_cast<std::int32_t>(core.mem_r16(window + 12u));
  const std::int32_t projected = ((static_cast<std::int32_t>(width) >> 1) << 12) / lens;
  const auto h = static_cast<std::uint16_t>((projected << 12) / horizontalScale);
  core.mem_w16(window + 16u,
               static_cast<std::uint16_t>(static_cast<std::int32_t>(left + right) >> 1));
  core.mem_w16(window + 18u,
               static_cast<std::uint16_t>(static_cast<std::int32_t>(top + bottom) >> 1));
  core.mem_w16(window + 14u, h);

  writePlane(core, layout, 0u, 0, 0, -0x1000, core.mem_r16(window + 10u));
  writePlane(core, layout, 1u, 0, 0, 0x1000, -static_cast<int>(core.mem_r16(window + 8u)));
  // The horizontal planes span the canvas; the vertical ones keep the retail width they scale.
  const std::uint32_t wideWidth =
      width + 2u * static_cast<std::uint32_t>(ScreenBounds::margin(core));
  const auto slopePair = [&](std::uint32_t scale, std::uint32_t span) {
    const std::uint32_t across = h * scale;
    const std::uint32_t along = span << 11;
    const std::uint32_t length =
        root(core, layout, (along >> 12) * (along >> 12) + (across >> 12) * (across >> 12));
    return std::array<int, 2>{static_cast<int>(across / length), static_cast<int>(along / length)};
  };
  core.mem_w32(layout.packetCursor, packet + 0xCu);
  const std::array<int, 2> vertical = slopePair(core.mem_r32(words + word::verticalScale), width);
  writePlane(core, layout, 2u, 0, vertical[0], vertical[1], 0);
  writePlane(core, layout, 3u, 0, -vertical[0], vertical[1], 0);
  const std::array<int, 2> horizontal =
      slopePair(core.mem_r32(words + word::horizontalScale), wideWidth);
  writePlane(core, layout, 4u, horizontal[0], 0, horizontal[1], 0);
  writePlane(core, layout, 5u, -horizontal[0], 0, horizontal[1], 0);
  const auto halfPair = [&](std::uint32_t span) {
    const auto half = static_cast<std::int32_t>(span) >> 1;
    const auto halfWord = static_cast<std::uint32_t>(half);
    const std::uint32_t length =
        root(core, layout, halfWord * halfWord + static_cast<std::uint32_t>(h) * h);
    return std::array<int, 2>{static_cast<int>((static_cast<std::uint32_t>(h) << 12) / length),
                              static_cast<int>((halfWord << 12) / length)};
  };
  const std::array<int, 2> heightPlane = halfPair(bottom - top);
  writePlane(core, layout, 6u, 0, heightPlane[0], heightPlane[1], 0);
  writePlane(core, layout, 7u, 0, -heightPlane[0], heightPlane[1], 0);
  const std::array<int, 2> widthPlane = halfPair(wideWidth);
  writePlane(core, layout, 8u, widthPlane[0], 0, widthPlane[1], 0);
  writePlane(core, layout, 9u, -widthPlane[0], 0, widthPlane[1], 0);

  // The first six planes into the camera's rotation.
  psx::cpu::Gte &gte = core.gte();
  for (std::uint32_t row = 0; row < 5u; ++row) {
    gte.writeControl(row, core.mem_r32(camera + 0x34u + row * 4u));
  }
  for (std::uint32_t index = 0; index < 3u; ++index) {
    for (const auto [from, to] :
         {std::array<std::uint32_t, 2>{layout.planes + index * 8u,
                                       layout.planes + rotatedPlanes + index * 6u},
          std::array<std::uint32_t, 2>{layout.planes + 0x18u + index * 8u,
                                       layout.planes + rotatedPlanesSecond + index * 6u}}) {
      gte.writeData(0u, core.mem_r32(from));
      gte.writeData(1u, core.mem_r32(from + 4u));
      gte.execute(mvmvaRotate);
      core.mem_w16(to, static_cast<std::uint16_t>(gte.readData(9u)));
      core.mem_w16(to + 2u, static_cast<std::uint16_t>(gte.readData(10u)));
      core.mem_w16(to + 4u, static_cast<std::uint16_t>(gte.readData(11u)));
    }
  }

  psx::cpu::callGuestNow(core, owner, layout.setGeomScreen, core.mem_r16(window + 14u));
  psx::cpu::callGuestNow(
      core, owner, layout.setGeomOffset, core.mem_r16(window + 16u), core.mem_r16(window + 18u));
  psx::cpu::callGuestNow(core, owner, layout.transposeRotation, camera + 0x34u, camera + 0x54u);
  const auto verticalScale = static_cast<std::int32_t>(core.mem_r32(words + word::verticalScale));
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    const std::uint32_t at = axis * 2u;
    core.mem_w16(
        camera + 0x74u + at,
        static_cast<std::uint16_t>((core.mem_r16s(camera + 0x54u + at) * horizontalScale) >> 12));
    core.mem_w16(
        camera + 0x7Au + at,
        static_cast<std::uint16_t>((core.mem_r16s(camera + 0x5Au + at) * verticalScale) >> 12));
    core.mem_w16(camera + 0x80u + at, core.mem_r16(camera + 0x60u + at));
  }
  if (layout.objectDrawSkip == 0u || core.mem_r32(layout.objectDrawSkip) == 0u) {
    for (const ObjectDraw &draw : layout.objectDraws) {
      core.r[psx::cpu::kA0] = draw.byte ? core.mem_r8(draw.list) : core.mem_r32(draw.list);
      // Bounded by the fields the cycle has to catch up, not by a turn count.
      psx::cpu::callGuestToReturnResuming(
          core, owner, draw.function, draw.returnPc, std::nullopt, psx::cpu::kUnboundedCallTurns);
    }
  }
  const std::uint32_t published = core.mem_r32(words + word::camera);
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    core.mem_w16(words + word::cameraNegated + axis * 2u,
                 static_cast<std::uint16_t>(
                     -static_cast<std::int32_t>(core.mem_r16(published + 0x3Au + axis * 2u))));
  }
  core.mem_w16(words + word::eyeHeight,
               static_cast<std::uint16_t>(
                   (static_cast<std::int32_t>(core.mem_r32(layout.cameraHeight)) >> 12) -
                   static_cast<std::int32_t>(core.mem_r16(published + 8u))));
  core.r[psx::cpu::kSp] = sp + frameSize;
  core.r[psx::cpu::kRa] = ra;
}

} // namespace spider::render
