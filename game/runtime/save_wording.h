#pragma once

#include <cstdint>

class Core;

namespace spider {

// Words the memory card messages as a PC game's saved games. Every text of both titles is reached
// through one table of string pointers, so the texts are rewritten in place, before the program
// starts. RE: spider-man-decomp docs/notes/saving.md.
struct TextTable {
  std::uint32_t entries;
  std::uint32_t count;
};

void rewordSaves(Core &core, const TextTable &table);

// The front end's own first line of the main menu's "memory / card"; the second is in the table.
void rewordMenuItem(Core &core, std::uint32_t text);

} // namespace spider
