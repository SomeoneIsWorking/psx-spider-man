#include "runtime/shell_overlay.h"

#include "core.h"

namespace spider {

std::uint32_t shellBase(Core &core, const OverlayList &list) {
  for (std::uint32_t entry = core.mem_r32(list.head); entry != 0u;
       entry = core.mem_r32(entry + list.next)) {
    if (core.mem_r32(entry + overlayHash) == shellHash) {
      return core.mem_r32(entry + overlayBase);
    }
  }
  return 0u;
}

} // namespace spider
