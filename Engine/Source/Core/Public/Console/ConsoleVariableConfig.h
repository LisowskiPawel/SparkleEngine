// Persistence of the console variables a user owns as settings, so they survive between sessions.

#pragma once

#include "Core/Public/Console/ConsoleVariableControl.h"
#include "Core/Public/CoreAPI.h"

#include <filesystem>
#include <span>

// A missing file keeps every default. An invalid value throws Diagnostics::Error naming the file.
SPARKLE_CORE_API void LoadConsoleVariableConfig(const std::filesystem::path& path);

// Saves the edited settings beside those the file already holds. A value that only the command line set is never saved.
SPARKLE_CORE_API void SaveConsoleVariableConfig(const std::filesystem::path& path, std::span<const ConsoleVariableControlValue> edited);
