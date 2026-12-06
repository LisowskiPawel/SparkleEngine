#pragma once

#include <filesystem>

namespace SparkleLauncher
{
	bool HasPreparedLevelScene(const std::filesystem::path& cooked, const std::filesystem::path& levelDocument);
}
