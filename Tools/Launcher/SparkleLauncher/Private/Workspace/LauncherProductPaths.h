#pragma once
#include <filesystem>
#include <string_view>

namespace SparkleLauncher
{
	bool HasBuildSources(const std::filesystem::path& root);
	std::filesystem::path ResolveToolExecutable(const std::filesystem::path& root, std::string_view target, std::string_view profile);
}
