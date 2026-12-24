#include "render/prompt_icons.h"

#include "core.h"
#include "gpu_device.h"
#include "host_input.h"

#include <algorithm>

namespace spider::render {
namespace {

struct Picture {
  std::uint32_t name;
  std::uint16_t button;
};
constexpr std::array pictures{Picture{0x58E8C48Bu, psx::input::kButtonCross},
                              Picture{0x7FD1A1DFu, psx::input::kButtonTriangle}};

// A texture record: the quad's u and v of each corner, with the CLUT above the first and the
// texture page above the second, then the name's hash and the next record of the list.
constexpr std::uint32_t firstCorner = 0x0u;
constexpr std::uint32_t secondCorner = 0x4u;
constexpr std::uint32_t lastCorners = 0x8u;
constexpr std::uint32_t nameHash = 0x14u;
constexpr std::uint32_t nextRecord = 0x20u;
constexpr std::uint32_t listMask = 0x1FFu;
constexpr int listLimit = 64;

std::uint32_t findTexture(Core &core, std::uint32_t textures, std::uint32_t name) {
  std::uint32_t record = core.mem_r32(textures + (name & listMask) * 4u);
  for (int walked = 0; record != 0u && walked < listLimit; ++walked) {
    if (core.mem_r32(record + nameHash) == name) {
      return record;
    }
    record = core.mem_r32(record + nextRecord);
  }
  return 0u;
}

} // namespace

std::span<const psx::present::OutlineFont> PromptIcons::fonts(Core &core, const Layout &layout) {
  core_ = &core;
  count_ = 0;
  for (const Picture &picture : pictures) {
    const std::uint32_t record = findTexture(core, layout.textures, picture.name);
    if (record == 0u) {
      continue;
    }
    const std::uint32_t first = core.mem_r32(record + firstCorner);
    const std::uint32_t second = core.mem_r32(record + secondCorner);
    const std::uint32_t last = core.mem_r32(record + lastCorners);
    const psx::gpu::TexPage page =
        psx::gpu::decodeTexPage(static_cast<std::uint16_t>(second >> 16));
    // Both pictures are loaded together and share their page.
    if (page.depth != psx::gpu::TexDepth::Indexed4 ||
        (count_ != 0 && (page.x != font_.page.x || page.y != font_.page.y))) {
      continue;
    }
    font_ = {
        .page = page, .textFace = "FiraSans-Regular.ttf", .symbolFace = "FiraSans-Regular.ttf"};
    font_.page.blend = 0;
    const std::uint32_t u = first & 0xFFu;
    const std::uint32_t v = first >> 8 & 0xFFu;
    glyphs_[count_] = {.u = static_cast<std::uint16_t>(u),
                       .v = static_cast<std::uint16_t>(v),
                       .width = static_cast<std::uint16_t>((second & 0xFFu) - u),
                       .height = static_cast<std::uint16_t>((last >> 8 & 0xFFu) - v),
                       .face = psx::present::OutlineFace::Prompt,
                       .button = picture.button,
                       .padArt = true};
    texels_[count_] = first;
    ++count_;
  }
  font_.glyphs = std::span(glyphs_).first(count_);
  return {&font_, count_ != 0 ? 1u : 0u};
}

// A picture is a flat textured quad (GP0 2Ch to 2Fh), alone in its packet.
std::optional<std::uint8_t> PromptIcons::glyphFont(std::uint32_t packet) const {
  if (core_ == nullptr || core_->mem_r32(packet + 4u) >> 26 != 0x2Cu >> 2) {
    return std::nullopt;
  }
  const auto known = std::span(texels_).first(count_);
  if (std::ranges::find(known, core_->mem_r32(packet + 12u)) == known.end()) {
    return std::nullopt;
  }
  return std::uint8_t{0};
}

} // namespace spider::render
