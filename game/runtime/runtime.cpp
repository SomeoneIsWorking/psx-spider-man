#include "runtime/runtime.h"

#include "game.h"
#include "runtime/title_painting.h"

namespace spider {

Runtime::Runtime(const psx::hle::StockVSync &vsync,
                 const psx::input::StockPadBuffers::Layout &pad,
                 std::uint32_t dmaCallbackTable)
    : vsync_(vsync), pad_(pad), dmaCallbacks_(dmaCallbackTable) {}

void Runtime::registerOverrides(Game &game) {
  vsync_.bind(game);
  dmaCallbacks_.bind(game);
}

void Runtime::deliverPad(Core &core, const psx::input::PadDelivery &delivery) {
  pad_.deliver(core, delivery);
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &aspectPolicy_;
}

std::optional<psx::present::ArtScene> Runtime::panelArt(psx::cd::Disc &disc) const {
  return titlePainting(disc);
}

} // namespace spider
