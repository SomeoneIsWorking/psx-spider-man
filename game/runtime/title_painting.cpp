#include "runtime/title_painting.h"

#include "disc_file.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace spider {
namespace {

constexpr const char *kDirectoryPath = "/CD.HED;1";
constexpr const char *kArchivePath = "/CD.WAD;1";
constexpr std::string_view kPaintingName = "title.bmr";

constexpr int kStoredWidth = 512;
constexpr int kStoredHeight = 240;
// The last two columns hold the next row's first pixels and the last row is noise.
constexpr int kWidth = 510;
constexpr int kHeight = 239;
// 512 pixels across a 4:3 screen of 240 lines.
constexpr double kPixelAspect = 320.0 / 512.0;

constexpr int kSpriteWidth = 256;
// GP0 texpage: 16-bit texels, the page's x in 64-halfword steps.
constexpr unsigned kDirectColourPage = 0x100u;
constexpr int kPageStep = 64;
// A texel of 0 draws nothing; the mask bit makes it black.
constexpr std::uint16_t kBlack = 0x8000;

struct Entry {
  std::uint32_t offset = 0;
  std::uint32_t size = 0;
};

std::uint32_t word(std::span<const std::uint8_t> bytes, std::size_t at) {
  std::uint32_t value = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(bytes[at + i]) << (8u * i);
  }
  return value;
}

// CD.HED: a NUL-ended name padded to four bytes, then offset and size; a byte that begins no name
// ends the list.
std::optional<Entry> findEntry(std::span<const std::uint8_t> directory, std::string_view wanted) {
  std::size_t at = 0;
  while (at < directory.size() && directory[at] != 0u && directory[at] != 0xFFu) {
    const auto rest = directory.subspan(at);
    const auto length = static_cast<std::size_t>(std::ranges::find(rest, 0u) - rest.begin());
    const std::size_t fields = (length + 4u) & ~std::size_t{3};
    if (fields + 8u > rest.size()) {
      break;
    }
    if (std::ranges::equal(rest.first(length), wanted)) {
      return Entry{.offset = word(rest, fields), .size = word(rest, fields + 4u)};
    }
    at += fields + 8u;
  }
  return std::nullopt;
}

} // namespace

std::optional<psx::present::ArtScene> titlePainting(psx::cd::Disc &disc) {
  std::vector<std::uint8_t> bytes;
  if (!psx::cd::readDiscFile(disc, kDirectoryPath, bytes)) {
    lucent::warn("picker", "the disc does not hold {}", kDirectoryPath);
    return std::nullopt;
  }
  const std::optional<Entry> entry = findEntry(bytes, kPaintingName);
  constexpr std::uint32_t pixelBytes = kStoredWidth * kStoredHeight * 2;
  if (!entry || entry->size < pixelBytes ||
      !psx::cd::readDiscFileRange(disc, kArchivePath, entry->offset, pixelBytes, bytes)) {
    lucent::warn("picker", "{} holds no {} to read", kArchivePath, kPaintingName);
    return std::nullopt;
  }

  psx::present::ArtUpload upload{.rect = {0, 0, kWidth, kHeight}, .words = {}};
  upload.words.reserve(static_cast<std::size_t>(kWidth) * kHeight);
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const std::size_t at = ((static_cast<std::size_t>(y) * kStoredWidth) + x) * 2u;
      const auto pixel = static_cast<std::uint16_t>(bytes[at] | (unsigned{bytes[at + 1u]} << 8u));
      upload.words.push_back(pixel == 0u ? kBlack : pixel);
    }
  }

  psx::present::ArtScene scene{.canvas = {0, 256, kWidth, kHeight}};
  scene.uploads.push_back(std::move(upload));
  for (int x = 0; x < kWidth; x += kSpriteWidth) {
    const auto page = static_cast<unsigned>(x / kPageStep);
    scene.sprites.push_back({.x = x,
                             .width = std::min(kSpriteWidth, kWidth - x),
                             .height = kHeight,
                             .texPage = static_cast<std::uint16_t>(kDirectColourPage | page)});
  }
  scene.pixelAspect = kPixelAspect;
  return scene;
}

} // namespace spider
