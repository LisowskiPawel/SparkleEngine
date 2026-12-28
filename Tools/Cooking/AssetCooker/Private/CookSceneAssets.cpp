// Cooks the scenes of one cook run, reusing every scene whose sources and cooked files are unchanged.

#include "AssetCookStages.h"
#include "CookRecord.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "CookTaskRange/Public/CookTaskRange.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "SceneCooker/Public/SceneCooker.h"
#include "ToolSupport/Public/ToolConsole.h"

#include <deque>
#include <format>
#include <utility>

struct StaleScene final
{
	const SceneCookEntry& entry;
	std::filesystem::path recordPath;
	CookRecord record;
	CookedSceneBuild build;
};

static std::filesystem::path BuildRecordPath(const SceneCookEntry& entry, const std::filesystem::path& cache)
{
	const std::filesystem::path scenePath = Paths::CookedSceneAsset(entry.levelId);
	std::filesystem::path path = cache / "Scenes" / scenePath.lexically_relative(Filesystem::GetCookedAssetRootPath());
	return path.replace_extension(".json");
}

static void PrepareScene(StaleScene& scene)
{
	ImportedScene imported = ImportSourceScene(scene.entry.sourcePath, scene.entry.requiredAnimation);
	RecordCookSource(scene.record, scene.entry.recipePath);
	RecordCookSource(scene.record, scene.entry.levelPath);
	for (const std::filesystem::path& source : imported.sourceFiles)
	{
		RecordCookSource(scene.record, source);
	}
	scene.build = BuildCookedScene(std::move(imported), scene.entry.levelId);
}

void CookSceneAssets(const ShowcaseCookPlan& plan, const std::filesystem::path& cache)
{
	const std::filesystem::path directories[]{Filesystem::GetCookedAssetRootPath()};
	SparkleTools::StagedFileSet files(directories);
	CookRecord sharedRecord = StartCookRecord();

	std::deque<StaleScene> stale;
	for (const SceneCookEntry& entry : plan.scenes)
	{
		std::filesystem::path recordPath = BuildRecordPath(entry, cache);
		if (!IsCookCurrent(recordPath))
		{
			stale.push_back({.entry = entry, .recordPath = std::move(recordPath), .record = sharedRecord});
		}
	}
	ToolConsole::Progress(std::format("Scenes to cook: {} of {} installed.", stale.size(), plan.scenes.size()));
	RunCookRange("Scenes", stale.size(), [&](std::size_t index) { PrepareScene(stale[index]); }, [&](std::size_t index) -> std::filesystem::path { return stale[index].entry.sourcePath; });

	for (StaleScene& scene : stale)
	{
		const std::size_t firstProduct = files.GetFiles().size();
		StageCookedScene(scene.build, scene.entry.levelId, files);
		for (const SparkleTools::StagedFile& product : files.GetFiles().subspan(firstProduct))
		{
			RecordCookProduct(scene.record, product);
		}
	}
	files.Commit();
	for (const StaleScene& scene : stale)
	{
		WriteCookRecord(scene.recordPath, scene.record);
	}
}
