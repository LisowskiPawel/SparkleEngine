// Reads offline Launcher recipes and checks only local files for installation and repair.

#include "Levels/LevelCatalog.h"

#include "Workspace/Public/ToolOutputPaths.h"
#include "SceneRecipe/Public/ProjectScene.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <format>
#include <set>
#include <string_view>
#include <tuple>
#include <utility>

static const std::filesystem::path kLauncherAssets = "Tools/Launcher/SparkleLauncher/Assets";

// Identities become file names of levels, locks and downloads.
static void RequireSafeIdentity(std::string_view id)
{
	const bool bInvalidComponent = id.empty() || Paths::MakeSafePathComponent(id) != id;
	const bool bInvalidId = bInvalidComponent || id.find('.') != std::string_view::npos;
	if (bInvalidId)
	{
		const std::string message = std::format("Catalog entry '{}' needs an identity of letters, digits, '-' and '_'.", id);
		throw Diagnostics::Error(message);
	}
}

// Discovery reads file sizes only. Sync verifies the hashes before installing anything.
static bool HasMissingFiles(const std::filesystem::path& root, const nlohmann::json& files, std::uintmax_t& missingBytes)
{
	bool bMissing = false;
	std::error_code error;
	for (const auto& [name, file] : files.items())
	{
		const auto size = file.at("bytes").get<std::uintmax_t>();
		const auto path = root / name;
		const bool bFileSizeDiffers = std::filesystem::file_size(path, error) != size;
		if (bFileSizeDiffers)
		{
			bMissing = true;
			missingBytes += size;
		}
	}

	return bMissing;
}

static bool ArchiveNeedsRepair(const std::filesystem::path& path)
{
	const bool bIsRegularFile = std::filesystem::is_regular_file(path);
	if (!bIsRegularFile)
	{
		return true;
	}

	try
	{
		std::uintmax_t bytes = 0;
		const std::string pathText = Files::ReadFileText(path);
		const auto manifest = nlohmann::json::parse(pathText);
		const bool bArchiveNeedsRepair = HasMissingFiles(path.parent_path(), manifest, bytes);
		return bArchiveNeedsRepair;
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
	pack.ManifestPath = level.RecipeDirectory / name;
	const bool bIsRegularFile = std::filesystem::is_regular_file(pack.ManifestPath);
	if (!bIsRegularFile)
	{
		const auto shared = level.RecipeDirectory.parent_path().parent_path() / "Shared";
		pack.ManifestPath = shared / name;
	}

	const std::string manifestPathText = Files::ReadFileText(pack.ManifestPath);
	const auto recipe = nlohmann::json::parse(manifestPathText);
	pack.SourcePageUrl = recipe.at("sourcePageUrl").get<std::string>();
	pack.bLocal = recipe.at("sourceUrl").get<std::string>().empty();

	pack.RootPath = level.AssetDirectory;
	const bool bHasFolder = recipe.contains("folder");
	if (bHasFolder)
	{
		const auto folder = recipe.at("folder").get<std::string>();
		RequireSafeIdentity(folder);
		pack.RootPath /= folder;
	}

	const auto relativeScenePath = level.SceneSourcePath.lexically_relative(pack.RootPath);
	pack.RequiredRelativePath = recipe.value("requiredRelativePath", relativeScenePath);
	const auto required = pack.RootPath / pack.RequiredRelativePath;
	const bool bInvalidPath = pack.RequiredRelativePath.empty() || !Paths::IsUnderRoot(required, pack.RootPath);
	if (bInvalidPath)
	{
		const std::string message = std::format("Pack '{}' needs its required file inside the pack.", id);
		throw Diagnostics::Error(message);
	}

	const bool bHasArchive = recipe.contains("archive");
	if (bHasArchive)
	{
		pack.bMissing = ArchiveNeedsRepair(pack.RootPath / ".sparkle-files.json");
		pack.DownloadBytes = recipe.at("archive").at("bytes").get<std::uintmax_t>();
	}
	else
	{
		const auto& files = recipe.at("files");
		pack.bMissing = HasMissingFiles(pack.RootPath, files, pack.DownloadBytes);
	}

	const bool bRegularFileNow = std::filesystem::is_regular_file(required);
	if (!bRegularFileNow)
	{
		pack.bMissing = true;
	}

	return pack;
}

LauncherLevel LoadLauncherLevel(const std::filesystem::path& workspace, const std::string& id)
{
	RequireSafeIdentity(id);

	LauncherLevel level;
	level.Id = id;
	level.RecipeDirectory = workspace / kLauncherAssets / "Levels" / id;
	const std::string jsonText = Files::ReadFileText(level.RecipeDirectory / "Card.json");
	const auto recipe = nlohmann::json::parse(jsonText);
	level.DisplayName = recipe.at("displayName").get<std::string>();
	level.Description = recipe.at("description").get<std::string>();

	const auto directory = SparkleTools::ShowcaseDirectory(workspace) / "Levels" / id;
	level.SourcePath = directory / (id + ".level");
	level.SceneSourcePath = ReadProjectScene(level.SourcePath).SourcePath;
	const bool bSceneSourcePathEmpty = level.SceneSourcePath.empty();
	if (bSceneSourcePathEmpty)
	{
		return level;
	}

	level.AssetDirectory = directory / "Assets";
	const auto packs = recipe.value("packs", std::vector<std::string>{});
	std::set<std::wstring> destinations;
	for (const auto& packId : packs)
	{
		AssetPack pack = ReadAssetPack(packId, level);

		// Each pack is replaced as a unit. Siblings must have independent destinations.
		const bool bSharesRoot = packs.size() > 1 && pack.RootPath == level.AssetDirectory;
		const auto destination = Paths::MakePathKey(pack.RootPath);
		const bool bDuplicateDestination = bSharesRoot || !destinations.insert(destination).second;
		if (bDuplicateDestination)
		{
			throw Diagnostics::Error("Overlapping asset packs for level: " + id);
		}

		level.AssetPacks.push_back(std::move(pack));
	}

	return level;
}

std::vector<LauncherLevel> ListLauncherLevels(const std::filesystem::path& workspace)
{
	std::vector<LauncherLevel> levels;
	const auto project = SparkleTools::ShowcaseDirectory(workspace);
	for (const auto& path : LevelParsing::ListLevelDocuments(project))
	{
		auto loadedLevel = LoadLauncherLevel(workspace, path.stem().string());
		levels.push_back(std::move(loadedLevel));
	}

	std::ranges::sort(
		levels,
		{},
		[](const LauncherLevel& level)
		{
			const bool bAfterEmpty = level.Id != "Empty";
			return std::tuple{bAfterEmpty, Strings::ToLowerCopy(level.DisplayName), std::string_view(level.Id)};
		});

	return levels;
}
