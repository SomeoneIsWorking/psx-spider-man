#include "runtime/sound_settings.h"

#include "config.h"
#include "core.h"
#include "native_dispatch.h"

#include <lucent/log.h>

namespace spider {
namespace {

std::uint32_t read(Core &core, SoundSettings::Word word) {
  switch (word.bytes) {
  case 1:
    return core.mem_r8(word.address);
  case 2:
    return core.mem_r16(word.address);
  default:
    return core.mem_r32(word.address);
  }
}

void write(Core &core, SoundSettings::Word word, std::uint32_t value) {
  if (read(core, word) == value) {
    return;
  }
  switch (word.bytes) {
  case 1:
    core.mem_w8(word.address, static_cast<std::uint8_t>(value));
    break;
  case 2:
    core.mem_w16(word.address, static_cast<std::uint16_t>(value));
    break;
  default:
    core.mem_w32(word.address, value);
    break;
  }
}

constexpr long wholeLevel = SoundSettings::kLevels.max;

std::uint32_t toGame(const SoundSettings::Setting &setting) {
  if (!setting.level) {
    return setting.value->get() != 0 ? 1u : 0u;
  }
  const auto percent =
      static_cast<std::uint32_t>(SoundSettings::kLevels.clamp(setting.value->get()));
  return (percent * setting.most + wholeLevel / 2) / wholeLevel;
}

long fromGame(const SoundSettings::Setting &setting, std::uint32_t held) {
  if (!setting.level) {
    return held != 0u ? 1 : 0;
  }
  constexpr long step = SoundSettings::kLevels.step;
  const long steps = wholeLevel / step;
  const auto most = static_cast<long>(setting.most);
  return SoundSettings::kLevels.clamp((static_cast<long>(held) * steps + most / 2) / most * step);
}

} // namespace

void SoundSettings::install(Core &core, const Layout &layout, void (*override)(Core *)) {
  psx::cpu::installNativeOverride(core, layout.applyRecord, "Spider Record_apply", override);
}

void SoundSettings::recordApplied(Core &core, const Layout &layout) {
  if (!psx::cpu::callOriginalOrPropagate(core, layout.applyRecord)) {
    return;
  }
  bool taken = false;
  for (const Setting &setting : layout.settings) {
    const long saved = fromGame(setting, read(core, setting.live));
    if (setting.value->layer() == psx::config::Layer::Default && saved != setting.value->get()) {
      setting.value->set(saved, psx::config::Layer::Value);
      lucent::info("sound", "{} {} taken from the save", setting.value->name(), saved);
      taken = true;
    }
  }
  if (taken) {
    psx::config::save_settings();
  }
  follow(core, layout);
}

void SoundSettings::follow(Core &core, const Layout &layout) {
  for (const Setting &setting : layout.settings) {
    if (setting.value->layer() != psx::config::Layer::Default) {
      const std::uint32_t value = toGame(setting);
      write(core, setting.live, value);
      write(core, setting.record, value);
    }
  }
}

} // namespace spider
