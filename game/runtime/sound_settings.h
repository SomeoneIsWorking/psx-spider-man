// sound_settings.h — the games' MUSIC AND SOUND page as settings of the port's menu.
//
// The settings file holds the levels and the game follows it, in the words its sound code reads and
// in the game record they are saved from. Until the player has set one himself, a loaded save's
// value is taken up.
#pragma once

#include "config_var.h"
#include "stepped_range.h"

#include <cstdint>
#include <span>
#include <string_view>

class Core;

namespace spider {

class SoundSettings {
public:
  struct Word {
    std::uint32_t address;
    std::uint32_t bytes;
  };
  // A level is a percentage here and 0 to `most` in the game; a choice is the same number in both.
  struct Setting {
    psx::config::Var<long> *value;
    Word live;
    Word record;
    std::uint32_t most;
    bool level = true;
  };
  struct Layout {
    std::span<const Setting> settings;
    // Record_apply copies the game record's values to the live words.
    std::uint32_t applyRecord;
  };
  // The steps the menu sets a level in.
  static constexpr psx::config::SteppedRange kLevels{.min = 0, .max = 100, .step = 5};

  template <const Layout &layout> static void install(Core &core) {
    install(core, layout, [](Core *guest) {
      recordApplied(*guest, layout);
    });
  }

  // Puts what the player has set into the game.
  static void follow(Core &core, const Layout &layout);

private:
  static void install(Core &core, const Layout &layout, void (*override)(Core *));
  static void recordApplied(Core &core, const Layout &layout);
};

} // namespace spider
