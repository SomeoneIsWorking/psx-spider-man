#include "runtime/save_wording.h"

#include "core.h"

#include <algorithm>
#include <array>
#include <lucent/log.h>
#include <string>
#include <string_view>

namespace spider {
namespace {

struct Wording {
  std::string_view card;
  std::string_view saves;
};

// A message's lines are separate texts, in screen order. "do not remove / memory card" follows the
// check, the format and the save; the second line is also the title of the load and save page.
constexpr auto wordings = std::to_array<Wording>({
    {"Please insert a memory", "The saved games"},
    {"card in memory card", "could not be opened"},
    {"slot 1 or press any", "press any"},
    {"The memory card in", "The saved games"},
    {"memory card slot 1 is", "could not be read."},
    {"unformatted. Press", "press"},
    {"unformatted. Do you", "do you want to"},
    {"want to format it ?", "start a new file ?"},
    {"formatting memory card", "preparing"},
    {"checking memory card", ""},
    {"do not remove", ""},
    {"memory card", "saved games"},
    {"Now Saving data", "now updating"},
    {"card", "game"},
    {"your memory card in", "no room is left for"},
    {"memory card slot 1 is full.", "another saved game."},
    {"insert a memory card with", ""},
    {"at least 1 free block or delete", ""},
    {"a block using the console's", ""},
    {"internal memory card manager.", ""},
    {"attempt to write to", "the game could"},
    {"memory card failed !", "not be saved !"},
    {"format failed !", "not saved !"},
    {"try again or insert", "the saved games"},
    {"a new memory card", "cannot be written"},
    {"format completed", "ready"},
    {"memory card contains", "there are"},
    {"no spider-man game save.", "no saved games yet."},
    {"no spider-man 2 saved games.", "no saved games yet."},
    {"Error reading from memory card.", "could not read the saved games."},
});
static_assert(std::ranges::all_of(wordings, [](const Wording &wording) {
  return wording.saves.size() <= wording.card.size();
}));

constexpr Wording menuItem{"memory", "saved"};

constexpr std::uint32_t longestText = 64;

std::string textAt(Core &core, std::uint32_t address) {
  std::string text;
  while (text.size() < longestText) {
    const auto byte =
        static_cast<char>(core.mem_r8(address + static_cast<std::uint32_t>(text.size())));
    if (byte == '\0') {
      break;
    }
    text.push_back(byte);
  }
  return text;
}

// Writes the new words over the old; false when the text at `address` is not `wording`'s.
bool reword(Core &core, std::uint32_t address, const Wording &wording) {
  if (textAt(core, address) != wording.card) {
    return false;
  }
  for (std::uint32_t at = 0; at < wording.saves.size(); ++at) {
    core.mem_w8(address + at, static_cast<std::uint8_t>(wording.saves[at]));
  }
  core.mem_w8(address + static_cast<std::uint32_t>(wording.saves.size()), 0u);
  return true;
}

} // namespace

void rewordSaves(Core &core, const TextTable &table) {
  std::uint32_t reworded = 0;
  for (std::uint32_t entry = 0; entry < table.count; ++entry) {
    const std::uint32_t address = core.mem_r32(table.entries + entry * 4u);
    for (const Wording &wording : wordings) {
      if (reword(core, address, wording)) {
        ++reworded;
        break;
      }
    }
  }
  lucent::info("saves", "{} card texts worded as saved games", reworded);
}

void rewordMenuItem(Core &core, std::uint32_t text) {
  reword(core, text, menuItem);
}

} // namespace spider
