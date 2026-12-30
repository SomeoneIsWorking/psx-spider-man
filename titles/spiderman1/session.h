#pragma once

#include "game_runtime.h"
#include "render/hud_edges.h"
#include "render/prompt_icons.h"
#include "replay/draw_replay.h"
#include "runtime/stick_camera.h"
#include "runtime/web_zip.h"
#include "spiderman1/stream_driver.h"

class Core;

namespace spider::spider1 {

// What one Core of Spider-Man owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState,
                      public WebZip::Owner,
                      public StickCamera::Owner,
                      public render::HudEdges::Owner,
                      public replay::DrawReplay::Owner {
public:
  explicit Session(Core &core);
  WebZip &webZip() override {
    return webZip_;
  }
  StickCamera &stickCamera() override {
    return stickCamera_;
  }
  render::HudEdges &hudEdges() override {
    return hudEdges_;
  }
  replay::DrawReplay &drawReplay() override {
    return drawReplay_;
  }

  StreamDriver stream;
  render::PromptIcons promptIcons;

private:
  WebZip webZip_;
  StickCamera stickCamera_;
  render::HudEdges hudEdges_;
  replay::DrawReplay drawReplay_;
};

// The session of the Game `core` belongs to; aborts when it has none or another title's.
Session &session(Core &core);

} // namespace spider::spider1
