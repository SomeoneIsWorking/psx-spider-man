#pragma once

struct Core;

namespace spider::spider1 {

// The waits of a level's script objects, one tick longer while a script plays the player. Each wait
// runs over by a tick, and the console's scenes had three-field ticks where the port's have two; a
// long chain of waits would fall behind the player's own list, which has no such overrun. RE:
// spider-man-decomp docs/notes/level-scripts.md.
class LevelTimers {
public:
  static void install(Core &core);

private:
  static void update(Core *core);
};

} // namespace spider::spider1
