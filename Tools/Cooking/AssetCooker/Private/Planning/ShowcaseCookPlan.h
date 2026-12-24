#pragma once

#include "Planning/CookDependencies.h"
#include "SourceImporters/Public/SourceSceneImporter.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct AssetCookerSceneEntry final
{
	std::string sourceId;
	std::filesystem::path sourcePath;
	std::filesystem::path sceneAsset;
	std::filesystem::path levelPath;
	std::optional<RequiredSourceAnimation> requiredAnimation;
};

struct ShowcaseCookPlan final
{
	std::filesystem::path projectRoot;
	std::int64_t observedBefore;
	CookFiles inputs;
	std::vector<AssetCookerSceneEntry> sceneEntries;
};

ShowcaseCookPlan BuildShowcaseCookPlan(const std::filesystem::path& projectRoot, std::int64_t observedBefore);
