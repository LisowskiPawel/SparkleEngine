#include "PCH.h"
#include "Level/LevelRegistry.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Assets/Public/Level/LevelDocument.h"

#include <ranges>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_levelRegistryLogger, "GameFramework.LevelRegistry");

LevelRegistry::LevelRegistry(const std::filesystem::path& projectRoot)
{
	try
	{
		for (const auto& entry : std::filesystem::directory_iterator(projectRoot / "Levels"))
		{
			if (entry.path().extension() == ".level" && entry.is_regular_file())
			{
				LoadLevelFile(entry.path());
			}
		}
	}
	catch (const std::filesystem::filesystem_error& error)
	{
		SPDLOG_LOGGER_WARN(g_levelRegistryLogger, "Could not discover level documents in '{}': {}.", projectRoot.string(), error.what());
	}

	if (!m_levels.contains("Empty"))
	{
		m_levels.try_emplace("Empty", LevelAsset{.Description = {.name = "Empty"}});
	}
}

void LevelRegistry::LoadLevelFile(const std::filesystem::path& path)
{
	try
	{
		auto description = LevelParsing::ReadLevelDescription(path);
		const auto fileLevelName = path.stem().string();
		if (description.name != fileLevelName)
		{
			SPDLOG_LOGGER_WARN(g_levelRegistryLogger, "Level filename '{}' does not match authored name '{}'.", fileLevelName, description.name);
			return;
		}
		m_levels.try_emplace(fileLevelName, LevelAsset{.Description = std::move(description), .SourcePath = path});
	}
	catch (const Diagnostics::Error& error)
	{
		SPDLOG_LOGGER_WARN(g_levelRegistryLogger, "Invalid level document '{}': {}", path.string(), error.what());
	}
}

LevelAsset* LevelRegistry::FindLevel(std::string_view name)
{
	const auto it = m_levels.find(name);
	return it != m_levels.end() ? &it->second : nullptr;
}

std::vector<std::string> LevelRegistry::GetLevelNames() const
{
	const auto names = std::views::keys(m_levels);
	return {names.begin(), names.end()};
}
