// Loads and saves the console variables marked as user settings as name=value lines of one text file.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <filesystem>

// A missing file keeps every default. An invalid value throws Diagnostics::Error naming the file.
SPARKLE_CORE_API void LoadConsoleVariableConfig(const std::filesystem::path& path);
SPARKLE_CORE_API void SaveConsoleVariableConfig(const std::filesystem::path& path);
