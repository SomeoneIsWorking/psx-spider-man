#include "spiderman1/shell_overlay.h"

#include "core.h"

namespace spider::spider1 {

std::uint32_t shellBase(Core &core) {
  for (std::uint32_t entry = core.mem_r32(overlayList); entry != 0u;
       entry = core.mem_r32(entry + overlayNext)) {
    if (core.mem_r32(entry + overlayHash) == shellHash) {
      return core.mem_r32(entry + overlayBase);
    }
  }
  return 0u;
}

} // namespace spider::spider1
