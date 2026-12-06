#include "PCH.h"
#include "Level/LevelRegistry.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Level/LevelAsset.h"
#include "Level/LevelDocumentReader.h"

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_levelRegistryLogger, "GameFramework.LevelRegistry");

LevelRegistry::LevelRegistry(const std::filesystem::path& projectRoot)
{
	DiscoverLevels(projectRoot);
}

LevelRegistry::~LevelRegistry() noexcept = default;

void LevelRegistry::DiscoverLevels(const std::filesystem::path& projectRoot)
{
	std::error_code error;
	std::filesystem::directory_iterator iterator(projectRoot / "Levels", error);
	const std::filesystem::directory_iterator end;
	while (!error && iterator != end)
	{
		const auto& entry = *iterator;
		const bool bRegularFile = entry.is_regular_file(error);
		const bool bLevelDocument = bRegularFile && entry.path().extension() == ".level";
		if (bLevelDocument)
		{
			LoadLevelFile(entry.path());
		}
		if (!error)
		{
			iterator.increment(error);
		}
	}
	if (error)
	{
		SPDLOG_LOGGER_WARN(g_levelRegistryLogger, "LevelRegistry: could not discover level documents in '{}': {}.", projectRoot.string(), error.message());
	}
	EnsureDefaultLevel();
}

void LevelRegistry::LoadLevelFile(const std::filesystem::path& path)
{
	try
	{
		auto description = LevelParsing::ReadLevelDescription(path);
		const auto& loadedLevelName = description.name;
		const std::string fileLevelName = path.stem().string();
		if (loadedLevelName != fileLevelName)
		{
			SPDLOG_LOGGER_WARN(g_levelRegistryLogger, "Level filename '{}' does not match authored name '{}'.", fileLevelName, loadedLevelName);
			return;
		}
		Register(std::make_unique<LevelAsset>(std::move(description), path));
	}
	catch (const Diagnostics::Error& error)
	{
		SPDLOG_LOGGER_WARN(g_levelRegistryLogger, "Invalid level document '{}': {}", path.string(), error.what());
	}
}

void LevelRegistry::EnsureDefaultLevel()
{
	if (FindLevel("Empty") == nullptr)
	{
		LevelDesc fallbackLevel;
		fallbackLevel.name = "Empty";
		Register(std::make_unique<LevelAsset>(std::move(fallbackLevel)));
	}
}

void LevelRegistry::Register(std::unique_ptr<LevelAsset> level)
{
	auto name = level->GetName();
	std::string nameKey(name);

	m_levels.try_emplace(std::move(nameKey), std::move(level));
}

LevelAsset* LevelRegistry::FindLevel(std::string_view name) const
{
	if (name.empty())
	{
		return nullptr;
	}

	auto it = m_levels.find(std::string(name));
	return it != m_levels.end() ? it->second.get() : nullptr;
}

std::vector<std::string> LevelRegistry::GetLevelNames() const
{
	std::vector<std::string> levelNames;
	levelNames.reserve(m_levels.size());
	for (const auto& levelEntry : m_levels)
	{
		levelNames.push_back(levelEntry.first);
	}
	std::sort(levelNames.begin(), levelNames.end());
	return levelNames;
}
