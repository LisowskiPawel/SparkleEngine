#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace SparkleLauncher
{
	std::optional<std::filesystem::path> TryResolveLauncherRoot(const std::filesystem::path& requestedRoot, std::string& outErrorMessage);
}
