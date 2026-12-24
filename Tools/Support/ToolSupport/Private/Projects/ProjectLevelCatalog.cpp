#include "ToolSupport/Public/ProjectLevelCatalog.h"

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <system_error>

const ProjectLevelCatalogEntry& ProjectLevelCatalog::GetLevel(std::string_view id) const
{
	const auto level = std::ranges::find(levels, id, &ProjectLevelCatalogEntry::id);
	if (level == levels.end())
	{
		throw Diagnostics::Error(std::format("Level '{}' is missing from the project level catalog.", id));
	}
	return *level;
}

std::optional<std::filesystem::path> ProjectAssetPack::FindMissingInput() const
{
	const auto required = rootPath / requiredRelativePath;
	std::error_code error;
	if (!std::filesystem::is_regular_file(required, error))
	{
		return required;
	}
	return std::nullopt;
}

std::optional<std::filesystem::path> ProjectLevelCatalog::FindMissingLevelSourceInput(const ProjectLevelCatalogEntry& level) const
{
	std::error_code error;
	if (!std::filesystem::is_regular_file(level.sourcePath, error))
	{
		return level.sourcePath;
	}
	if (!level.sceneSourcePath.empty() && !std::filesystem::is_regular_file(level.sceneSourcePath, error))
	{
		return level.sceneSourcePath;
	}
	return FindMissingAssetPackInput(level.assetPackId);
}

std::optional<std::filesystem::path> ProjectLevelCatalog::FindMissingAssetPackInput(std::string_view assetPackId) const
{
	const auto pack = assetPacks.find(assetPackId);
	return pack == assetPacks.end() ? std::nullopt : pack->second.FindMissingInput();
}
