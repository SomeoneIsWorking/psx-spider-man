#pragma once

#include "game_runtime.h"
#include "runtime/web_zip.h"

namespace spider::enterelectro {

// What one Core of Enter Electro owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState, public WebZip::Owner {
public:
  Session();
  WebZip &webZip() override {
    return webZip_;
  }

private:
  WebZip webZip_;
};

} // namespace spider::enterelectro
