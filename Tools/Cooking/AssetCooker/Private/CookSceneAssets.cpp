// Cooks the scenes of one cook run, reusing every scene whose sources and cooked files are unchanged.

#include "AssetCookStages.h"
#include "CookRecord.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "CookExecution/Public/CookTaskRange.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "SceneCooker/Public/SceneCooker.h"
#include "CookExecution/Public/CookConsole.h"

#include <deque>
#include <format>
#include <utility>

struct StaleScene final
{
	const ProjectScene& Entry;
	std::filesystem::path RecordPath;
	CookRecord Record;
	CookedSceneBuild Build;
};

static std::filesystem::path BuildRecordPath(const ProjectScene& entry, const std::filesystem::path& cache)
{
	const std::filesystem::path scenePath = Paths::CookedSceneAsset(entry.LevelId);
	const auto cookedAssetRootPath = Filesystem::GetCookedAssetRootPath();
	std::filesystem::path path = cache / "Scenes" / scenePath.lexically_relative(cookedAssetRootPath);
	auto recordPath = path.replace_extension(".json");
	return recordPath;
}

static void PrepareScene(StaleScene& scene)
{
	ImportedScene imported = ImportSourceScene(scene.Entry.SourcePath, scene.Entry.ImportSettings);

	RecordCookSource(scene.Record, scene.Entry.RecipePath);
	RecordCookSource(scene.Record, scene.Entry.LevelPath);
	for (const std::filesystem::path& source : imported.SourceFiles)
	{
		RecordCookSource(scene.Record, source);
	}

	scene.Build = BuildCookedScene(std::move(imported), scene.Entry.LevelId);
}

static std::deque<StaleScene> FindStaleScenes(const ShowcaseCookPlan& plan, const std::filesystem::path& cache)
{
	const CookRecord sharedRecord = StartCookRecord();

	std::deque<StaleScene> stale;
	for (const ProjectScene& entry : plan.Scenes)
	{
		std::filesystem::path recordPath = BuildRecordPath(entry, cache);
		const bool bIsCookCurrent = IsCookCurrent(recordPath);
		if (!bIsCookCurrent)
		{
			stale.push_back({.Entry = entry, .RecordPath = std::move(recordPath), .Record = sharedRecord});
		}
	}

	return stale;
}

void CookSceneAssets(const ShowcaseCookPlan& plan, const std::filesystem::path& cache)
{
	const std::filesystem::path directories[]{Filesystem::GetCookedAssetRootPath()};
	SparkleTools::StagedFileSet files(directories);

	auto stale = FindStaleScenes(plan, cache);
	const auto staleCount = stale.size();
	const auto sceneCount = plan.Scenes.size();
	const std::string progressMessage = std::format("Scenes to cook: {} of {} installed.", staleCount, sceneCount);
	CookConsole::Progress(progressMessage);

	RunCookRange("Scenes", stale.size(), [&](std::size_t index) { PrepareScene(stale[index]); }, [&](std::size_t index) -> std::filesystem::path { return stale[index].Entry.SourcePath; });

	for (StaleScene& scene : stale)
	{
		const std::size_t firstProduct = files.GetFiles().size();
		StageCookedScene(scene.Build, scene.Entry.LevelId, files);

		for (const SparkleTools::StagedFile& product : files.GetFiles().subspan(firstProduct))
		{
			RecordCookProduct(scene.Record, product);
		}
	}

	files.Commit();

	for (const StaleScene& scene : stale)
	{
		WriteCookRecord(scene.RecordPath, scene.Record);
	}
}
