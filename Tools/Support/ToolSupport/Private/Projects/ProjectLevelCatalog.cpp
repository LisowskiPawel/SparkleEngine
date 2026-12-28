// The levels and source asset packs a project offers to its tools.

#include "ToolSupport/Public/ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <format>
#include <system_error>

static bool IsMissing(const std::filesystem::path& file)
{
	std::error_code error;
	return !std::filesystem::is_regular_file(file, error);
}

const ProjectLevelCatalogEntry& ProjectLevelCatalog::GetLevel(std::string_view id) const
{
	const auto level = std::ranges::find(levels, id, &ProjectLevelCatalogEntry::id);
	if (level == levels.end())
	{
		throw Diagnostics::Error(std::format("Level '{}' is missing from the project level catalog.", id));
	}
	return *level;
}

std::optional<std::filesystem::path> ProjectLevelCatalog::FindMissingSource(const ProjectLevelCatalogEntry& level) const
{
	if (IsMissing(level.sourcePath))
	{
		return level.sourcePath;
	}
	if (!level.sceneSourcePath.empty() && IsMissing(level.sceneSourcePath))
	{
		return level.sceneSourcePath;
	}
	const auto pack = assetPacks.find(level.assetPackId);
	if (pack != assetPacks.end() && IsMissing(pack->second.GetRequiredPath()))
	{
		return pack->second.GetRequiredPath();
	}
	return std::nullopt;
}

std::vector<const ProjectAssetPack*> ProjectLevelCatalog::FindPacksToAcquire(const ProjectLevelCatalogEntry& level) const
{
	const std::optional<std::filesystem::path> missing = FindMissingSource(level);
	const auto pack = assetPacks.find(level.assetPackId);
	if (!missing || pack == assetPacks.end())
	{
		return {};
	}
	const bool bSuppliedByPack = Paths::IsUnderRoot(*missing, pack->second.extractionPath);
	if (!bSuppliedByPack && !FindPackToPrepare(level))
	{
		return {};
	}

	std::vector<const ProjectAssetPack*> packs;
	for (const auto& candidate : {pack, assetPacks.find(pack->second.addOnPackId)})
	{
		if (candidate != assetPacks.end() && IsMissing(candidate->second.GetRequiredPath()))
		{
			packs.push_back(&candidate->second);
		}
	}
	return packs;
}

const ProjectAssetPack* ProjectLevelCatalog::FindPackToPrepare(const ProjectLevelCatalogEntry& level) const
{
	const auto pack = assetPacks.find(level.assetPackId);
	const bool bPrepared = pack != assetPacks.end() && !pack->second.prepareModule.empty() && pack->second.preparedPath == level.sceneSourcePath;
	return bPrepared && IsMissing(level.sceneSourcePath) ? &pack->second : nullptr;
}
