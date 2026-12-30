// collision_ray.h — the engine's own collision ray, cast from native code. RE: spider-man-decomp
// docs/notes/web-zip.md (both titles).
#pragma once

#include <cstdint>
#include <string_view>

class Core;

namespace spider {

// A place or a direction in the games' 20.12 world.
struct GuestVec {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::int32_t z = 0;
};
GuestVec readGuestVec(Core &core, std::uint32_t address);
// Three halfwords, 0x1000 = 1.
GuestVec readGuestNormal(Core &core, std::uint32_t address);
void writeGuestVec(Core &core, std::uint32_t address, const GuestVec &v);

struct CollisionRay {
  // Ray_begin(ray) and Ray_cast(ray, 1).
  std::uint32_t begin;
  std::uint32_t cast;

  struct Hit {
    bool hit = false;
    std::int32_t distance = 0; // world units
    GuestVec point;
    GuestVec normal;
    std::uint16_t surfaceFlags = 0;
  };
  // The bytes a ray record takes in either title.
  static constexpr std::uint32_t kBytes = 0xA0u;

  // Casts through the record at `ray`, kBytes of guest memory the caller owns.
  Hit operator()(Core &core,
                 std::string_view owner,
                 std::uint32_t ray,
                 const GuestVec &from,
                 const GuestVec &to) const;
  // The result words a cast left in a ray record.
  static Hit read(Core &core, std::uint32_t ray);
};

} // namespace spider
