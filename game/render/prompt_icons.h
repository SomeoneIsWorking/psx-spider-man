// prompt_icons.h — the menus' button pictures, drawn as the key or button the player has set.
#pragma once

#include "outline_text.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

class Core;

namespace spider::render {

class PromptIcons final : public psx::present::OutlineGlyphs {
public:
  // The game's texture table: 512 lists of records by the low bits of a name's hash.
  struct Layout {
    std::uint32_t textures;
  };

  // The pictures where the loaded screen's textures hold them now.
  std::span<const psx::present::OutlineFont> fonts(Core &core, const Layout &layout);
  [[nodiscard]] std::optional<std::uint8_t> glyphFont(std::uint32_t packet) const override;

private:
  static constexpr std::size_t kIcons = 2; // Cross, Triangle

  Core *core_ = nullptr;
  std::size_t count_ = 0;
  // The u, v and CLUT of each picture's corner, as its packets hold them.
  std::array<std::uint32_t, kIcons> texels_{};
  std::array<psx::present::OutlineGlyph, kIcons> glyphs_;
  psx::present::OutlineFont font_;
};

} // namespace spider::render
