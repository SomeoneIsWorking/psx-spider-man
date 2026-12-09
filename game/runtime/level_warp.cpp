#include "runtime/level_warp.h"

#include "core.h"

#include <lucent/log.h>
#include <utility>

namespace spider {

LevelWarp::LevelWarp(const Layout &layout) : layout_(layout) {}

std::string LevelWarp::readName(Core &core, std::uint32_t address) const {
  std::string text;
  for (std::uint32_t index = 0; index < layout_.nameCapacity; ++index) {
    const auto byte = static_cast<char>(core.mem_r8(address + index));
    if (byte == '\0') {
      break;
    }
    text.push_back(byte);
  }
  return text;
}

int LevelWarp::tableCount(Core &core) const {
  int rows = 0;
  while (rows < static_cast<int>(layout_.rowLimit) && !tableName(core, rows).empty()) {
    ++rows;
  }
  return rows;
}

std::string LevelWarp::tableName(Core &core, int row) const {
  if (row < 0 || row >= static_cast<int>(layout_.rowLimit)) {
    return {};
  }
  return readName(core,
                  core.mem_r32(layout_.levelTable +
                               static_cast<std::uint32_t>(row) * layout_.rowBytes + rowName));
}

std::string LevelWarp::currentName(Core &core) const {
  return readName(core, layout_.levelName);
}

std::string LevelWarp::arm(std::string name) {
  armed_ = std::move(name);
  return lucent::format("ok: warp armed for {}", *armed_);
}

std::optional<std::string> LevelWarp::apply(Core &core, bool atFrameBoundary) {
  if (!armed_ || !atFrameBoundary || core.mem_r32(layout_.modeState) != 0) {
    return std::nullopt;
  }
  std::string name = std::move(*armed_);
  armed_.reset();
  for (std::size_t index = 0; index <= name.size(); ++index) {
    const char byte = index < name.size() ? name[index] : '\0';
    core.mem_w8(layout_.levelName + static_cast<std::uint32_t>(index),
                static_cast<std::uint8_t>(byte));
  }
  core.mem_w32(layout_.modeState, layout_.levelSelector);
  // The level is played, not the attract demo the warp may have interrupted.
  core.mem_w32(layout_.demoPlayback, 0);
  lucent::info("warp", "level {} requested", name);
  return name;
}

} // namespace spider
