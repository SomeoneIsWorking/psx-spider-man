#include "runtime/controls.h"

#include "core.h"
#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>
#include <string_view>

namespace spider {
namespace {

using namespace psx::input;

constexpr std::uint16_t kImpactWeb = kButtonTriangle | kButtonUp;
constexpr std::uint16_t kWebYank = kButtonTriangle | kButtonDown;
constexpr std::uint16_t kWebDome = kButtonTriangle | kButtonRight;
constexpr std::uint16_t kWebSpikes = kButtonTriangle | kButtonLeft;

// The titles differ only in what L2 does. Start closes the pause menu whatever row is chosen, so
// Enter is Confirm and P pauses.
constexpr auto keys(const char *l2) {
  return std::array{
      KeyBinding{
          "confirm", "Confirm", kButtonCross, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
      KeyBinding{"back", "Back", kButtonTriangle, {SDL_SCANCODE_BACKSPACE}, {}},
      KeyBinding{"jump", "Jump", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K}, {kPadSouth}},
      KeyBinding{"punch", "Punch", kButtonSquare, {kMouseLeft, SDL_SCANCODE_J}, {kPadWest}},
      KeyBinding{"kick", "Kick", kButtonCircle, {kMouseRight, SDL_SCANCODE_L}, {kPadEast}},
      KeyBinding{"web", "Web Trap", kButtonTriangle, {SDL_SCANCODE_Q, SDL_SCANCODE_I}, {kPadNorth}},
      KeyBinding{"grab",
                 "Grab",
                 kButtonSquare | kButtonTriangle,
                 {kMouseMiddle, SDL_SCANCODE_G},
                 {kPadRightStick}},
      KeyBinding{impactWebAction, "Impact Webbing", kImpactWeb, {SDL_SCANCODE_R}, {}},
      KeyBinding{webYankAction, "Web Yank", kWebYank, {SDL_SCANCODE_F}, {}},
      KeyBinding{webDomeAction, "Web Dome", kWebDome, {SDL_SCANCODE_C}, {}},
      KeyBinding{webSpikesAction, "Web Spikes", kWebSpikes, {SDL_SCANCODE_V}, {}},
      KeyBinding{"swing", "Web Swing", kButtonR2, {SDL_SCANCODE_LSHIFT}, {kPadRightTrigger}},
      KeyBinding{"zip", "Web Zip", kButtonR1, {SDL_SCANCODE_E}, {kPadRightShoulder}},
      KeyBinding{"aim", "Aim Web", kButtonL1, {SDL_SCANCODE_LCTRL}, {kPadLeftShoulder}},
      KeyBinding{"target", l2, kButtonL2, {SDL_SCANCODE_TAB}, {kPadLeftTrigger}},
      KeyBinding{"pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
  };
}

constexpr auto kSpiderMan1 = keys("Look at Enemy");
constexpr auto kEnterElectro = keys("Next Target");

// A button that is off until the player adds it.
constexpr TouchButton spare(
    const char *id, const char *icon, std::uint16_t button, float x, float y, bool latch = false) {
  return {.id = id,
          .icon = icon,
          .button = button,
          .corner = TouchCorner::BottomRight,
          .x = x,
          .y = y,
          .size = 0.9F,
          .latch = latch,
          .spare = true};
}

// What every moment needs, round the right thumb. The rest is reached through these: the stick with
// Web is a web move, Swing on a wall zips up it, Punch with Web grabs. Aim stays on after a tap:
// the left thumb aims, the right one shoots. Both games keep their compass low on the right, 3.3
// to 4.9 from the edge and up to 1.4, so nothing stands there.
// The first two are for menus and stand where Jump and Swing do in play.
constexpr std::array kTouch{
    TouchButton{"confirm", "confirm", kButtonCross, TouchCorner::BottomRight, 0.8F, 0.85F, 1.4F},
    TouchButton{"menu_back", "back", kButtonTriangle, TouchCorner::BottomRight, 0.8F, 2.45F, 1.2F},
    TouchButton{"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"jump", "jump", kButtonCross, TouchCorner::BottomRight, 0.8F, 0.85F, 1.4F},
    TouchButton{"punch", "punch", kButtonSquare, TouchCorner::BottomRight, 2.2F, 0.75F, 1.2F},
    TouchButton{"kick", "kick", kButtonCircle, TouchCorner::BottomRight, 2.1F, 2.05F, 1.2F},
    TouchButton{"swing", "web_swing", kButtonR2, TouchCorner::BottomRight, 0.8F, 2.45F, 1.2F},
    TouchButton{"web", "web_shot", kButtonTriangle, TouchCorner::BottomRight, 3.4F, 2.4F, 1.1F},
    spare("zip", "skip", kButtonR1, 2.1F, 3.2F),
    spare("aim", "target", kButtonL1, 3.2F, 3.45F, true),
    spare(impactWebAction, "fire", kImpactWeb, 4.8F, 2.35F),
    spare(webYankAction, "back", kWebYank, 4.3F, 3.4F),
    spare(webDomeAction, "shield", kWebDome, 5.85F, 2.35F),
    spare(webSpikesAction, "power4", kWebSpikes, 5.35F, 3.4F),
};

constexpr std::uint32_t kSetupWords = 4;
constexpr std::uint32_t kSetups = 2;

} // namespace

KeyLayout spiderMan1Keys() {
  return kSpiderMan1;
}

KeyLayout enterElectroKeys() {
  return kEnterElectro;
}

TouchLayout touchControls() {
  return {.buttons = kTouch};
}

std::uint32_t touchButtonsShown(TouchMoment moment) {
  constexpr std::uint32_t confirm = 1u << 0;
  constexpr std::uint32_t back = 1u << 1;
  constexpr std::uint32_t pause = 1u << 2;
  static_assert(std::string_view(kTouch[2].id) == "pause");
  switch (moment) {
  case TouchMoment::FrontEnd:
    return confirm | back | pause;
  case TouchMoment::Paused:
    return confirm | pause;
  case TouchMoment::Play:
    break;
  }
  return ~(confirm | back);
}

void keepStockButtons(Core &core, const ButtonSetup &setup) {
  for (std::uint32_t word = 0; word < kSetupWords * kSetups; ++word) {
    const std::uint32_t stock = core.mem_r32(setup.stock + word % kSetupWords * 4u);
    const std::uint32_t chosen = setup.chosen + word * 4u;
    if (core.mem_r32(chosen) != stock) {
      core.mem_w32(chosen, stock);
    }
  }
}

} // namespace spider
