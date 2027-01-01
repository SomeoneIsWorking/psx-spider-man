#pragma once

#include "vertex_places.h"

#include <cstdint>
#include <optional>

class Core;

namespace spider::render {

// How far an edge vertex's place moves of the whole pixel its word is stepped: enough to cover the
// seam to a neighbour split otherwise, too little to shift the picture.
inline constexpr float edgeCover = 0.25F;

// The projection the GTE holds: H and the screen offset, in pixels.
struct Projection {
  float focal = 0.0F;
  float centreX = 0.0F;
  float centreY = 0.0F;

  [[nodiscard]] static Projection read(Core &core);
};

// A face's corner in view space, as exact as its projection was, with its texture coordinates.
struct ViewCorner {
  float x = 0.0F;
  float y = 0.0F;
  float z = 0.0F;
  float u = 0.0F;
  float v = 0.0F;
  psx::cpu::NotedPlace noted;

  // The projected vertex at `projected` (SXY, view z) with its whole view x and y at `view`; none
  // where nothing noted its place.
  [[nodiscard]] static std::optional<ViewCorner>
  read(Core &core, const Projection &projection, std::uint32_t projected, std::uint32_t view);
};

} // namespace spider::render
