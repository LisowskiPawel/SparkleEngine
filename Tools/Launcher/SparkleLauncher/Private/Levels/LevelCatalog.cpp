// Reads offline Launcher recipes and checks only local files for installation and repair.

#include "Levels/LevelCatalog.h"

#include "ToolSupport/Public/ToolOutputPaths.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <format>
#include <set>
#include <utility>

static const std::filesystem::path kLauncherAssets = "Tools/Launcher/SparkleLauncher/Assets";

// Identities become file names of levels, locks and downloads.
static void RequireSafeIdentity(std::string_view id)
{
	if (id.empty() || Paths::MakeSafePathComponent(id) != id || id.find('.') != std::string_view::npos)
	{
		throw Diagnostics::Error(std::format("Catalog entry '{}' needs an identity of letters, digits, '-' and '_'.", id));
	}
}

// Discovery reads file sizes only. Sync verifies the hashes before installing anything.
static bool HasMissingFiles(const std::filesystem::path& root, const nlohmann::json& files, std::uintmax_t& missingBytes)
{
	bool missing = false;
	std::error_code error;
	for (const auto& [name, file] : files.items())
	{
		const auto size = file.at("bytes").get<std::uintmax_t>();
		const auto path = root / name;
		if (std::filesystem::file_size(path, error) != size)
		{
			missing = true;
			missingBytes += size;
		}
	}
	return missing;
}

static bool ArchiveNeedsRepair(const std::filesystem::path& path)
{
	if (!std::filesystem::is_regular_file(path))
	{
		return true;
	}
	try
	{
		std::uintmax_t bytes = 0;
		return HasMissingFiles(path.parent_path(), nlohmann::json::parse(Files::ReadFileText(path)), bytes);
	}
	catch (const nlohmann::json::exception&)
	{
		return true;
	}
}

static AssetPack ReadAssetPack(const std::string& id, const LauncherLevel& level)
{
	RequireSafeIdentity(id);
	AssetPack pack;
	const auto name = id + ".pack.json";
	pack.manifestPath = level.recipeDirectory / name;
	if (!std::filesystem::is_regular_file(pack.manifestPath))
	{
		const auto shared = level.recipeDirectory.parent_path().parent_path() / "Shared";
		pack.manifestPath = shared / name;
	}
	const auto recipe = nlohmann::json::parse(Files::ReadFileText(pack.manifestPath));
	pack.sourcePageUrl = recipe.at("sourcePageUrl").get<std::string>();
	pack.bLocal = recipe.at("sourceUrl").get<std::string>().empty();
	pack.rootPath = level.assetDirectory;
	if (recipe.contains("folder"))
	{
		const auto folder = recipe.at("folder").get<std::string>();
		RequireSafeIdentity(folder);
		pack.rootPath /= folder;
	}
	pack.requiredRelativePath = recipe.value("requiredRelativePath", level.sceneSourcePath.lexically_relative(pack.rootPath));
	const auto required = pack.rootPath / pack.requiredRelativePath;
	if (pack.requiredRelativePath.empty() || !Paths::IsUnderRoot(required, pack.rootPath))
	{
		throw Diagnostics::Error(std::format("Pack '{}' needs its required file inside the pack.", id));
	}
	if (recipe.contains("archive"))
	{
		pack.bMissing = ArchiveNeedsRepair(pack.rootPath / ".sparkle-files.json");
		pack.downloadBytes = recipe.at("archive").at("bytes").get<std::uintmax_t>();
	}
	else
	{
		pack.bMissing = HasMissingFiles(pack.rootPath, recipe.at("files"), pack.downloadBytes);
	}
	if (!std::filesystem::is_regular_file(required))
	{
		pack.bMissing = true;
	}
	return pack;
}

LauncherLevel LoadLauncherLevel(const std::filesystem::path& workspace, const std::string& id)
{
	RequireSafeIdentity(id);
	LauncherLevel level;
	level.id = id;
	level.recipeDirectory = workspace / kLauncherAssets / "Levels" / id;
	const auto recipe = nlohmann::json::parse(Files::ReadFileText(level.recipeDirectory / "Card.json"));
	level.displayName = recipe.at("displayName").get<std::string>();
	level.description = recipe.at("description").get<std::string>();
	const auto directory = SparkleTools::ShowcaseDirectory(workspace) / "Levels" / id;
	level.sourcePath = directory / (id + ".level");
	const auto sceneFile = directory / "Scene.json";
	if (!std::filesystem::is_regular_file(sceneFile))
	{
		return level;
	}

	level.assetDirectory = directory / "Assets";
	const auto scene = nlohmann::json::parse(Files::ReadFileText(sceneFile)).at("sourcePath").get<std::filesystem::path>();
	level.sceneSourcePath = (level.assetDirectory / scene).lexically_normal();
	if (!Paths::IsUnderRoot(level.sceneSourcePath, level.assetDirectory))
	{
		throw Diagnostics::Error("Scene source must stay inside the level directory: " + id);
	}

	const auto packs = recipe.value("packs", std::vector<std::string>{});
	std::set<std::wstring> destinations;
	for (const auto& packId : packs)
	{
		AssetPack pack = ReadAssetPack(packId, level);
		// Each pack is replaced as a unit. Siblings must have independent destinations.
		if ((packs.size() > 1 && pack.rootPath == level.assetDirectory) || !destinations.insert(Paths::MakePathKey(pack.rootPath)).second)
		{
			throw Diagnostics::Error("Overlapping asset packs for level: " + id);
		}
		level.bNeedsSync |= pack.bMissing;
		level.bNeedsLocalFiles |= pack.bMissing && pack.bLocal;
		level.assetPacks.push_back(std::move(pack));
	}
	return level;
}

std::vector<LauncherLevel> ListLauncherLevels(const std::filesystem::path& workspace)
{
	std::vector<LauncherLevel> levels;
	const auto project = SparkleTools::ShowcaseDirectory(workspace);
	for (const auto& path : LevelParsing::ListLevelDocuments(project))
	{
		levels.push_back(LoadLauncherLevel(workspace, path.stem().string()));
	}
	std::ranges::sort(levels, {}, &LauncherLevel::displayName);
	std::ranges::stable_partition(levels, [](const LauncherLevel& level) { return level.sceneSourcePath.empty(); });
	return levels;
}
