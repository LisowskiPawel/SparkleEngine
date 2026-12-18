#pragma once

#include <filesystem>

struct ProjectLevelCatalogEntry;

namespace SparkleLauncher
{
	bool HasPreparedLevelScene(const std::filesystem::path& cooked, const ProjectLevelCatalogEntry& level);
}
