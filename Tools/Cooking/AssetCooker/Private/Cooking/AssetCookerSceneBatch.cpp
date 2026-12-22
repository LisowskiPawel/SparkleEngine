#include "Cooking/AssetCookStages.h"

#include "CookTaskRange.h"
#include "CookedSceneBuild.h"
#include "CookedSceneGenerationWriter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Planning/CookDependencies.h"
#include "SceneCooker.h"
#include "SourceSceneImporter.h"
#include "ToolConsole.h"

#include <algorithm>
#include <deque>
#include <format>
#include <utility>

struct SceneCookItem final
{
	const AssetCookerSceneEntry& entry;
	CookedSceneBuild build;
	CookFiles inputs;
};

static std::filesystem::path SceneDependencyPath(const AssetCookerSceneEntry& entry, const std::filesystem::path& cache)
{
	const auto path = Paths::CookedSceneAsset(entry.sceneAsset);
	auto relative = path.lexically_relative(Filesystem::GetCookedAssetRootPath());
	relative.replace_extension(".json");
	return cache / relative;
}

static bool SceneCurrent(const AssetCookerSceneEntry& entry, const CookFiles& tools, const std::filesystem::path& cache)
{
	const auto dependencies = ReadCookDependencies(SceneDependencyPath(entry, cache));
	const bool bMatchingTools = dependencies && dependencies->tools == tools;
	const bool bCurrentInputs = bMatchingTools && CookInputsCurrent(dependencies->inputs);
	if (!bCurrentInputs)
	{
		return false;
	}
	return dependencies->inputs.contains(CookDependencyPath(entry.levelPath)) && dependencies->inputs.contains(CookDependencyPath(entry.sourcePath))
		&& dependencies->products.contains(Paths::Normalize(Paths::CookedSceneAsset(entry.sceneAsset)))
		&& std::ranges::all_of(dependencies->products, [&](const auto& product) { return CookProductCurrent(product.first, *dependencies); });
}

static void PlanSceneWork(
	const ShowcaseCookPlan& plan,
	const CookFiles& tools,
	const std::filesystem::path& cache,
	std::deque<SceneCookItem>& stale,
	std::vector<const AssetCookerSceneEntry*>& retained)
{
	auto entry = plan.sceneEntries.begin();
	const auto end = plan.sceneEntries.end();
	try
	{
		const Files::FileSetReadScope dependencies(cache);
		const Files::FileSetReadScope assets(Filesystem::GetCookedAssetRootPath());
		for (; entry != end; ++entry)
		{
			if (SceneCurrent(*entry, tools, cache))
			{
				retained.push_back(&*entry);
			}
			else
			{
				stale.push_back({.entry = *entry});
			}
		}
	}
	catch (const Diagnostics::Error&)
	{
		// A missing or busy accepted set cannot be reused.
	}
	for (; entry != end; ++entry)
	{
		stale.push_back({.entry = *entry});
	}
}

static void PrepareScene(SceneCookItem& item, std::uint64_t observedBefore)
{
	const auto& entry = item.entry;
	auto imported = ImportSourceScene(entry.sourcePath, entry.requiredAnimation);
	item.inputs = ObserveSceneInputs(imported, observedBefore);
	for (const auto& material : imported.materials)
	{
		for (const auto& texture : material.textureSources)
		{
			RecordTextureSource(item.inputs, texture.sourcePath, observedBefore);
		}
	}
	item.build = SceneCooker::Build(std::move(imported), entry.sourceId);
}

static void PublishScenes(
	const ShowcaseCookPlan& plan,
	std::deque<SceneCookItem>& stale,
	std::span<const AssetCookerSceneEntry* const> retained,
	const CookFiles& tools,
	const std::filesystem::path& cache)
{
	const std::filesystem::path roots[]{Filesystem::GetCookedAssetRootPath(), cache};
	Files::FileSetPublisher publisher(roots);
	const auto catalog = CookDependencyPath(plan.projectRoot / "Levels.catalog");
	auto inputs = plan.inputs;
	for (auto& item : stale)
	{
		const auto level = CookDependencyPath(item.entry.levelPath);
		CookDependencies dependencies{.tools = tools, .inputs = {{catalog, plan.inputs.at(catalog)}, {level, plan.inputs.at(level)}}};
		dependencies.inputs.merge(item.inputs);
		const auto firstProduct = publisher.GetStagedFileCount();
		CookedSceneGenerationWriter::Stage(item.build, item.entry.sceneAsset, publisher);
		RecordCookOutputs(dependencies, publisher, firstProduct, publisher.GetStagedFileCount());
		const auto output = publisher.StageFile(SceneDependencyPath(item.entry, cache));
		WriteCookDependencies(output.StagedPath, dependencies);
		inputs.merge(dependencies.inputs);
	}

	for (const auto* entry : retained)
	{
		if (!SceneCurrent(*entry, tools, cache))
		{
			throw Diagnostics::Error("A retained scene changed before publication.");
		}
	}
	if (!CookInputsCurrent(inputs) || ObserveCookTools({}, plan.observedBefore) != tools)
	{
		throw Diagnostics::Error("Scene cook dependencies changed before publication.");
	}
	publisher.Publish();
}

void CookSceneAssets(const ShowcaseCookPlan& plan, const std::filesystem::path& scratch)
{
	const auto tools = ObserveCookTools({}, plan.observedBefore);
	const auto cache = scratch / "Scenes";
	std::deque<SceneCookItem> stale;
	std::vector<const AssetCookerSceneEntry*> retained;
	PlanSceneWork(plan, tools, cache, stale, retained);
	if (stale.empty())
	{
		// An Empty-only workspace still needs a publication lock for the runtime reader.
		if (plan.sceneEntries.empty())
		{
			const std::filesystem::path roots[]{Filesystem::GetCookedAssetRootPath()};
			const Files::FileSetPublisher empty(roots);
			ToolConsole::Progress("No scene assets selected.");
			return;
		}
		ToolConsole::Progress(std::format("Scene assets up to date ({} selected).", retained.size()));
		return;
	}

	Cooking::RunCookRange(
		"Scenes prepared",
		stale.size(),
		[&](std::size_t index) { PrepareScene(stale[index], plan.observedBefore); },
		[&](std::size_t index) -> const std::filesystem::path& { return stale[index].entry.sourcePath; });

	ToolConsole::Progress("Finalizing scene assets...");
	PublishScenes(plan, stale, retained, tools, cache);
}
