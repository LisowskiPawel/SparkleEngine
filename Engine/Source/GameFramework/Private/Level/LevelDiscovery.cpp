// Finds the levels a project offers.

#include "Level/LevelDiscovery.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Strings/StringUtils.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_levelDiscoveryLogger, "GameFramework.LevelDiscovery");

static void LoadLevelFile(const std::filesystem::path& path, LevelSession::LevelsByName& levels)
{
	try
	{
		LevelDesc description = LevelParsing::ReadLevelDescription(path);
		const std::string fileLevelName = Strings::ToNarrow(path.stem().native());
		if (description.name != fileLevelName)
		{
			SPDLOG_LOGGER_WARN(g_levelDiscoveryLogger, "Level filename '{}' does not match authored name '{}'.", fileLevelName, description.name);
			return;
		}
		if (!description.sceneAsset.empty() && !std::filesystem::is_regular_file(Paths::CookedSceneAsset(description.sceneAsset)))
		{
			return;
		}
		levels.try_emplace(fileLevelName, std::move(description));
	}
	catch (const Diagnostics::Error& error)
	{
		SPDLOG_LOGGER_WARN(g_levelDiscoveryLogger, "Invalid level document '{}': {}", Strings::ToNarrow(path.native()), error.what());
	}
}

LevelSession::LevelsByName DiscoverLevels(const std::filesystem::path& projectRoot)
{
	LevelSession::LevelsByName levels;
	try
	{
		for (const auto& path : LevelParsing::ListLevelDocuments(projectRoot))
		{
			LoadLevelFile(path, levels);
		}
	}
	catch (const std::filesystem::filesystem_error& error)
	{
		SPDLOG_LOGGER_WARN(g_levelDiscoveryLogger, "Could not discover level documents in '{}': {}.", Strings::ToNarrow(projectRoot.native()), error.what());
	}

	levels.try_emplace("Empty", LevelDesc{.name = "Empty"});
	return levels;
}
