#include "runtime/web_moves.h"

#include "core.h"
#include "game.h"
#include "guest_abi.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/controls.h"

#include <lucent/log.h>

#include <array>
#include <optional>

namespace spider {
namespace {

// The pad record: 16 bytes a button, +0 held; the analog stick's two bytes, down first, valid while
// the pad's kind is the DualShock's.
constexpr std::uint32_t padLeft = 0x80u;
constexpr std::uint32_t padRight = 0x90u;
constexpr std::uint32_t padUp = 0xA0u;
constexpr std::uint32_t padDown = 0xB0u;
constexpr std::uint32_t padWeb = 0x110u;
constexpr std::uint32_t padStickDown = 0x168u;
constexpr std::uint32_t padStickRight = 0x169u;
constexpr std::uint32_t padKind = 0x16Cu;
constexpr std::uint32_t kindAnalog = 0x73u;

// A full push either way, as Player_readStick turns a d-pad press into one.
constexpr std::uint8_t pushedForward = 0x7Fu;
constexpr std::uint8_t pushedBack = 0x81u;

struct Move {
  const char *action;
  std::uint32_t direction;
  std::uint8_t down;
  std::uint8_t right;
};
constexpr std::array moves{Move{impactWebAction, padUp, pushedBack, 0u},
                           Move{webYankAction, padDown, pushedForward, 0u},
                           Move{webDomeAction, padRight, 0u, pushedForward},
                           Move{webSpikesAction, padLeft, 0u, pushedBack}};

std::optional<Move> asked(Core &core, std::uint32_t pad) {
  for (const Move &move : moves) {
    if (core.game->pad.actionDown(move.action)) {
      return move;
    }
  }
  const bool stickPushed =
      core.mem_r32(pad + padKind) == kindAnalog &&
      (core.mem_r8(pad + padStickDown) != 0u || core.mem_r8(pad + padStickRight) != 0u);
  for (const Move &move : moves) {
    if (stickPushed && core.mem_r8(pad + move.direction) != 0u) {
      return move;
    }
  }
  return std::nullopt;
}

} // namespace

void WebMoves::install(Core &core, const Layout &layout, void (*override)(Core *)) {
  psx::cpu::installNativeOverride(core, layout.playerWeb, "Spider Player_web", override);
}

void WebMoves::playerWeb(Core &core, const Layout &layout) {
  const std::uint32_t player = core.r[psx::cpu::kA0];
  const std::uint32_t pad = core.mem_r32(player + layout.padRecord);
  std::optional<Move> move;
  if (player == core.mem_r32(layout.playerList) && core.mem_r32(layout.demoPlayback) == 0u &&
      pad != 0u && core.mem_r8(pad + padWeb) != 0u) {
    move = asked(core, pad);
  }
  if (!move) {
    (void)psx::cpu::callOriginalOrPropagate(core, layout.playerWeb);
    return;
  }
  const std::uint8_t down = core.mem_r8(player + layout.stickDown);
  const std::uint8_t right = core.mem_r8(player + layout.stickRight);
  core.mem_w8(player + layout.stickDown, move->down);
  // A yank goes to the side he is steered to.
  if (move->direction != padDown) {
    core.mem_w8(player + layout.stickRight, move->right);
  }
  core.mem_w32(player + layout.webSeen, 1u);
  core.mem_w32(player + layout.webFromRun, 0u);
  if (!psx::cpu::callOriginalOrPropagate(core, layout.playerWeb)) {
    return;
  }
  core.mem_w8(player + layout.stickDown, down);
  core.mem_w8(player + layout.stickRight, right);
  if (core.r[psx::cpu::kV0] != 0u) {
    lucent::debug("webmoves", "{}", move->action);
  }
}

} // namespace spider
