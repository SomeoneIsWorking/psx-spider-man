#pragma once

#include "game_runtime.h"
#include "render/hud_edges.h"
#include "render/prompt_icons.h"
#include "replay/draw_replay.h"
#include "runtime/web_zip.h"

class Core;

namespace spider::enterelectro {

// What one Core of Enter Electro owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState,
                      public WebZip::Owner,
                      public render::HudEdges::Owner,
                      public replay::DrawReplay::Owner {
public:
  Session();
  WebZip &webZip() override {
    return webZip_;
  }
  render::HudEdges &hudEdges() override {
    return hudEdges_;
  }
  replay::DrawReplay &drawReplay() override {
    return drawReplay_;
  }

  render::PromptIcons promptIcons;

private:
  WebZip webZip_;
  render::HudEdges hudEdges_;
  replay::DrawReplay drawReplay_;
};

// The session of the Game `core` belongs to; aborts when it has none or another title's.
Session &session(Core &core);

} // namespace spider::enterelectro
