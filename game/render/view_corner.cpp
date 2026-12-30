#include "render/view_corner.h"

#include "core.h"

#include <cmath>

namespace spider::render {

Projection Projection::read(Core &core) {
  constexpr float offsetUnit = 1.0F / 65536.0F;
  psx::cpu::Gte &gte = core.gte();
  const auto offset = [&](std::uint32_t reg) {
    return static_cast<float>(static_cast<std::int32_t>(gte.readControl(reg))) * offsetUnit;
  };
  return {.focal = static_cast<float>(gte.readControl(26u) & 0xFFFFu),
          .centreX = offset(24u),
          .centreY = offset(25u)};
}

std::optional<ViewCorner> ViewCorner::read(Core &core,
                                           const Projection &projection,
                                           std::uint32_t projected,
                                           std::uint32_t view) {
  constexpr std::uint32_t projectedZ = 4u;
  const std::optional<psx::cpu::NotedPlace> noted =
      core.vertexPlaces.at(projected, core.mem_r32(projected));
  if (!noted) {
    return std::nullopt;
  }
  ViewCorner corner{.noted = *noted};
  const auto whole = [&](std::uint32_t at) {
    return static_cast<float>(static_cast<std::int16_t>(core.mem_r16(at)));
  };
  const float z = whole(projected + projectedZ);
  const GtePlace &place = noted->place;
  // The GTE divides by H/2 at least, so a corner nearer than that was not projected where it is: it
  // has only the whole units.
  if (std::abs(place.z - z) < 2.0F && projection.focal > 0.0F) {
    corner.x = (place.x - projection.centreX) * place.z / projection.focal;
    corner.y = (place.y - projection.centreY) * place.z / projection.focal;
    corner.z = place.z;
  } else {
    corner.x = whole(view);
    corner.y = whole(view + 2u);
    corner.z = z;
  }
  return corner;
}

} // namespace spider::render
