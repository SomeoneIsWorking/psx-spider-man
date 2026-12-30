#pragma once

#include <cstdint>
#include <optional>
#include <string>

class Core;

namespace spider {

// A level arrival of the warp catalogue: what the level script's change-level command (0xB5)
// raises, the name in the level name buffer and the level-change selector in the main mode word,
// with the attract demo flag cleared. Each title supplies its own RE'd layout and the frame
// boundary it applies at.
// Not from an open pause menu: its memory stays taken and the next load runs out of it.
class LevelWarp {
public:
  // A level table row's name pointer.
  static constexpr std::uint32_t rowName = 4u;

  struct Layout {
    // Level table: fixed rows with the name pointer at rowName, ended by an empty name.
    std::uint32_t levelTable;
    std::uint32_t rowBytes;
    std::uint32_t rowLimit;
    // The change-level command copies at most this many characters, then a terminator.
    std::uint32_t nameCapacity;
    std::uint32_t levelName;
    // The gameplay loop runs while zero; main's level route runs on levelSelector.
    std::uint32_t modeState;
    std::uint32_t levelSelector;
    // Non-zero while the level runs as an attract demo.
    std::uint32_t demoPlayback;
  };

  explicit LevelWarp(const Layout &layout);

  // The level table's names in row order, read from guest memory.
  int tableCount(Core &core) const;
  std::string tableName(Core &core, int row) const;
  // The current level's name, from the guest's level name buffer.
  std::string currentName(Core &core) const;
  // Arms a name from the level table; the returned text answers the client.
  std::string arm(std::string name);
  // Raises the armed request when the caller stands at its gameplay loop's frame boundary and the
  // guest has no exit of its own pending; returns the level applied.
  std::optional<std::string> apply(Core &core, bool atFrameBoundary);

private:
  std::string readName(Core &core, std::uint32_t address) const;

  Layout layout_;
  std::optional<std::string> armed_;
};

} // namespace spider
