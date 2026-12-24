#pragma once

#include <filesystem>
#include <string_view>

struct ProjectLevelCatalogEntry;

namespace SparkleLauncher
{
	bool HasPreparedSharedContent(const std::filesystem::path& cooked, std::string_view graphicsApi);
	bool HasPreparedLevelScene(const std::filesystem::path& cooked, const ProjectLevelCatalogEntry& level);
}
