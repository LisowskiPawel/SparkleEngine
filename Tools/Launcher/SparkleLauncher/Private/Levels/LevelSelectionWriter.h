#pragma once

#include <filesystem>
#include <string>

namespace SparkleLauncher
{
	bool WriteLevelSelection(const std::filesystem::path& projectRoot, const std::string& levelId, std::string& error);
}
