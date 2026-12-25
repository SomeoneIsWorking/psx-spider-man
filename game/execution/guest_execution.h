#pragma once

#include "execution_exit.h"

#include <cstdint>
#include <functional>
#include <string_view>

class Core;

namespace spider {

// Logs a turn that stopped without returning; true when it returned or the process exited.
bool reportExecutionResult(const Core &core,
                           const psx::cpu::ExecutionResult &result,
                           std::string_view owner);

inline constexpr std::uint32_t longestGameplayFrame = 4u;

using ExecuteSlice = std::function<psx::cpu::ExecutionResult(Core &core, std::uint32_t address)>;

// Runs a gameplay frame from its last frame wait's return. Work that crosses a field edge goes on
// to the frame's own wait, so the frame is one present of all its fields and has in-betweens; one
// that has crossed `longestGameplayFrame` edges ends there: a level change does not come back to
// that wait.
psx::cpu::ExecutionResult executeGameplayFrame(Core &core, const ExecuteSlice &execute);

} // namespace spider
