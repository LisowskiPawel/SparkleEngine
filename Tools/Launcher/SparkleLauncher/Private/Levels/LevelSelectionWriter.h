#pragma once

#include <filesystem>
#include <span>
#include <string>

namespace SparkleLauncher
{
	bool WriteLevelSelection(const std::filesystem::path& projectRoot, std::span<const std::string> levelIds, std::string& outErrorMessage);
}
