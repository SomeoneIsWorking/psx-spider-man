#include "spiderman2/session.h"

#include "spiderman2/guest_facts.h"

#include "core.h"
#include "game.h"

#include <cstdlib>
#include <lucent/log.h>

namespace spider::enterelectro {

Session::Session()
    : webZip_(webZipLayout), stickCamera_(stickCameraLayout), drawReplay_(replayLayout) {}

Session &session(Core &core) {
  auto *found =
      core.game != nullptr ? dynamic_cast<Session *>(core.game->sessionState.get()) : nullptr;
  if (found == nullptr) {
    lucent::error("spider2", "an Enter Electro native owner ran on a Core with no such session");
    std::abort();
  }
  return *found;
}

} // namespace spider::enterelectro
