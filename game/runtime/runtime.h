#pragma once

#include "game_runtime.h"
#include "guest_widescreen_projection.h"
#include "stock_dma_callbacks.h"
#include "stock_pad_buffers.h"
#include "stock_vsync.h"

#include <cstdint>
#include <optional>

namespace spider {

// What both Spider-Man titles share at the framework seam: libetc VSync as the field boundary,
// libpad's receive buffers, libapi's DMA callback table, and the Record picture whose 16:9 canvas
// carries the margins.
class Runtime : public psx::game::GameRuntime {
public:
  void registerOverrides(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;
  // Both pad decoders (Spider-Man 1 0x8006B514, Enter Electro 0x80076730) read ID 0x73 and its
  // stick bytes.
  bool analogPad() const override {
    return true;
  }
  // The title screen's painting.
  std::optional<psx::present::ArtScene> panelArt(psx::cd::Disc &disc) const override;

protected:
  Runtime(const psx::hle::StockVSync &vsync,
          const psx::input::StockPadBuffers::Layout &pad,
          std::uint32_t dmaCallbackTable);

private:
  psx::hle::StockVSync vsync_;
  psx::input::StockPadBuffers pad_;
  psx::hle::StockDmaCallbacks dmaCallbacks_;
  psx::present::GuestWidescreenProjection aspectPolicy_;
};

} // namespace spider
