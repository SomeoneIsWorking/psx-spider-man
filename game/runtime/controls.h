// controls.h — both Spider-Man titles' controls: keyboard and mouse, controller, and touch screen.
// docs/controls.md gives the reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

#include <cstdint>

class Core;

namespace spider {

// The web moves, which the originals ask for with the web button and a direction (WebMoves).
inline constexpr const char *impactWebAction = "impact_web";
inline constexpr const char *webYankAction = "web_yank";
inline constexpr const char *webDomeAction = "web_dome";
inline constexpr const char *webSpikesAction = "web_spikes";

psx::input::KeyLayout spiderMan1Keys();
psx::input::KeyLayout enterElectroKeys();
psx::input::TouchLayout touchControls();
// Its buttons that mean something then, a bit for each by its place.
enum class TouchMoment : std::uint8_t { FrontEnd, Paused, Play };
std::uint32_t touchButtonsShown(TouchMoment moment);

// Which buttons jump, web, punch and kick: the four words the game's own CONTROLLER CONFIGURATION
// writes, for the digital pad and then for the analog one, and the stock four its kid mode always
// uses.
struct ButtonSetup {
  std::uint32_t stock;
  std::uint32_t chosen;
};
// Keeps the stock buttons: the port's Controls page changes them, by the actions' names.
void keepStockButtons(Core &core, const ButtonSetup &setup);

} // namespace spider
