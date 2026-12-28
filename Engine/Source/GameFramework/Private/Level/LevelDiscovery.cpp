// Finds the levels a project offers.

#include "Level/LevelDiscovery.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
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
		const auto stem = path.stem();
		const auto& nativeStem = stem.native();
		const std::string fileLevelName = Strings::ToNarrow(nativeStem);
		const bool bNameDiffers = description.Name != fileLevelName;
		if (bNameDiffers)
		{
			SPDLOG_LOGGER_WARN(g_levelDiscoveryLogger, "Level filename '{}' does not match authored name '{}'.", fileLevelName, description.Name);
			return;
		}

		const bool bSceneAssetEmpty = description.SceneAsset.empty();
		if (!bSceneAssetEmpty)
		{
			const auto scenePath = Paths::CookedSceneAsset(description.SceneAsset);
			const bool bIsRegularFile = std::filesystem::is_regular_file(scenePath);
			if (!bIsRegularFile)
			{
				return;
			}
		}

		levels.try_emplace(fileLevelName, std::move(description));
	}
	catch (const Diagnostics::Error& error)
	{
		const auto& nativePath = path.native();
		const std::string pathText = Strings::ToNarrow(nativePath);
		SPDLOG_LOGGER_WARN(g_levelDiscoveryLogger, "Invalid level document '{}': {}", pathText, error.what());
	}
}

LevelSession::LevelsByName DiscoverProjectLevels()
{
	const auto& projectRoot = Filesystem::GetProjectPath();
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
		const auto& nativeProjectRoot = projectRoot.native();
		const std::string rootText = Strings::ToNarrow(nativeProjectRoot);
		SPDLOG_LOGGER_WARN(g_levelDiscoveryLogger, "Could not discover level documents in '{}': {}.", rootText, error.what());
	}

	levels.try_emplace("Empty", LevelDesc{.Name = "Empty"});
	return levels;
}
