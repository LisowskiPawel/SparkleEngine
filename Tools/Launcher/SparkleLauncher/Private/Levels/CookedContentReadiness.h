#pragma once

#include <filesystem>
#include <string_view>

namespace SparkleLauncher
{
	bool HasPreparedSharedContent(const std::filesystem::path& cooked, std::string_view graphicsApi);
}
