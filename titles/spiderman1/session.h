#pragma once

#include "game_runtime.h"
#include "runtime/web_zip.h"
#include "spiderman1/draw_replay.h"
#include "spiderman1/stream_driver.h"

class Core;

namespace spider::spider1 {

// What one Core of Spider-Man owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState, public WebZip::Owner {
public:
  explicit Session(Core &core);
  WebZip &webZip() override {
    return webZip_;
  }

  StreamDriver stream;
  DrawReplay drawReplay;

private:
  WebZip webZip_;
};

// The session of the Game `core` belongs to; aborts when it has none or another title's.
Session &session(Core &core);

} // namespace spider::spider1
