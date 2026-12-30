#include "runtime/collision_ray.h"

#include "core.h"
#include "guest_call.h"

namespace spider {
namespace {

// Start +0, end +0xC, hit distance +0x40 (world units), hit record +0x68, point +0x6C, normal
// halfwords +0x78, surface +0x80 with its flag halfword at +0xE.
constexpr std::uint32_t rayEnd = 0xCu;
constexpr std::uint32_t rayDistance = 0x40u;
constexpr std::uint32_t rayHit = 0x68u;
constexpr std::uint32_t rayPoint = 0x6Cu;
constexpr std::uint32_t rayNormal = 0x78u;
constexpr std::uint32_t raySurface = 0x80u;
constexpr std::uint32_t surfaceFlagsAt = 0xEu;

} // namespace

GuestVec readGuestVec(Core &core, std::uint32_t address) {
  return {static_cast<std::int32_t>(core.mem_r32(address)),
          static_cast<std::int32_t>(core.mem_r32(address + 4u)),
          static_cast<std::int32_t>(core.mem_r32(address + 8u))};
}

GuestVec readGuestNormal(Core &core, std::uint32_t address) {
  return {core.mem_r16s(address), core.mem_r16s(address + 2u), core.mem_r16s(address + 4u)};
}

void writeGuestVec(Core &core, std::uint32_t address, const GuestVec &v) {
  core.mem_w32(address, static_cast<std::uint32_t>(v.x));
  core.mem_w32(address + 4u, static_cast<std::uint32_t>(v.y));
  core.mem_w32(address + 8u, static_cast<std::uint32_t>(v.z));
}

CollisionRay::Hit CollisionRay::operator()(Core &core,
                                           std::string_view owner,
                                           std::uint32_t ray,
                                           const GuestVec &from,
                                           const GuestVec &to) const {
  writeGuestVec(core, ray, from);
  writeGuestVec(core, ray + rayEnd, to);
  psx::cpu::callGuestNow(core, owner, begin, ray);
  psx::cpu::callGuestNow(core, owner, cast, ray, 1u);
  return read(core, ray);
}

CollisionRay::Hit CollisionRay::read(Core &core, std::uint32_t ray) {
  const std::uint32_t surface = core.mem_r32(ray + raySurface);
  return {.hit = core.mem_r32(ray + rayHit) != 0u,
          .distance = static_cast<std::int32_t>(core.mem_r32(ray + rayDistance)),
          .point = readGuestVec(core, ray + rayPoint),
          .normal = readGuestNormal(core, ray + rayNormal),
          .surfaceFlags =
              surface == 0u ? std::uint16_t{0} : core.mem_r16(surface + surfaceFlagsAt)};
}

} // namespace spider
