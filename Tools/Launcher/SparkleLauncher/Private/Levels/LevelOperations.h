#pragma once

#include <filesystem>
#include <stop_token>
#include <string>

namespace SparkleLauncher
{
	inline constexpr auto kAssetSyncScript = "Tools/Launcher/SparkleLauncher/Scripts/SyncAssetPack.cmake";

	std::string SyncLevel(const std::filesystem::path& workspace, const std::string& levelId, std::stop_token stop);
}
