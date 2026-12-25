// Imports, cooks and commits the scenes of one cook run, skipping scenes whose inputs are unchanged.

#include "Cooking/AssetCookStages.h"

#include "CookTaskRange/Public/CookTaskRange.h"
#include "SceneCooker/Public/CookedSceneBuild.h"
#include "SceneCooker/Public/CookedSceneGenerationWriter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Planning/CookDependencies.h"
#include "ToolSupport/Public/ProjectLevelCatalog.h"
#include "SceneCooker/Public/SceneCooker.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "ToolSupport/Public/ToolConsole.h"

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
	const auto dependencyPath = SceneDependencyPath(entry, cache);
	const auto dependencies = ReadCookDependencies(dependencyPath);
	const bool bMatchingTools = dependencies && dependencies->tools == tools;
	const bool bCurrentInputs = bMatchingTools && CookInputsCurrent(dependencies->inputs);
	if (!bCurrentInputs)
	{
		return false;
	}

	const auto levelInput = CookDependencyPath(entry.levelPath);
	const auto sourceInput = CookDependencyPath(entry.sourcePath);
	const auto sceneAssetPath = Paths::CookedSceneAsset(entry.sceneAsset);
	const auto sceneProduct = Paths::Normalize(sceneAssetPath);
	return dependencies->inputs.contains(levelInput) && dependencies->inputs.contains(sourceInput) && dependencies->products.contains(sceneProduct)
		&& std::ranges::all_of(dependencies->products, [&](const auto& product) { return CookProductCurrent(product.first, *dependencies); });
}

static std::vector<const AssetCookerSceneEntry*> FindCurrentScenes(const ShowcaseCookPlan& plan, const CookFiles& tools, const std::filesystem::path& cache)
{
	std::vector<const AssetCookerSceneEntry*> current;
	try
	{
		const Files::DirectoryReadLock dependencies(cache);
		const Files::DirectoryReadLock assets(Filesystem::GetCookedAssetRootPath());
		for (const auto& entry : plan.sceneEntries)
		{
			if (SceneCurrent(entry, tools, cache))
			{
				current.push_back(&entry);
			}
		}
	}
	catch (const Diagnostics::Error&)
	{
		// A missing or busy accepted set cannot be reused.
		current.clear();
	}
	return current;
}

static void PrepareScene(SceneCookItem& item, std::int64_t observedBefore)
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

static void CommitScenes(
	const ShowcaseCookPlan& plan,
	std::deque<SceneCookItem>& stale,
	std::span<const AssetCookerSceneEntry* const> retained,
	const CookFiles& tools,
	const std::filesystem::path& cache)
{
	const std::filesystem::path roots[]{Filesystem::GetCookedAssetRootPath(), cache};
	Files::StagedFileSet files(roots);
	const auto catalog = CookDependencyPath(plan.projectRoot / kProjectLevelCatalogFile);
	auto inputs = plan.inputs;
	for (auto& item : stale)
	{
		const auto level = CookDependencyPath(item.entry.levelPath);
		CookDependencies dependencies{.tools = tools, .inputs = {{catalog, plan.inputs.at(catalog)}, {level, plan.inputs.at(level)}}};
		dependencies.inputs.merge(item.inputs);
		const auto firstProduct = files.GetFileCount();
		StageCookedScene(item.build, item.entry.sceneAsset, files);
		RecordCookOutputs(dependencies, files, firstProduct, files.GetFileCount());
		const auto dependencyPath = SceneDependencyPath(item.entry, cache);
		const auto output = files.StageFile(dependencyPath);
		WriteCookDependencies(output.StagedPath, dependencies);
		inputs.merge(dependencies.inputs);
	}

	for (const auto* entry : retained)
	{
		if (!SceneCurrent(*entry, tools, cache))
		{
			throw Diagnostics::Error("A retained scene changed before commit.");
		}
	}
	if (!CookInputsCurrent(inputs) || ObserveCookTools({}, plan.observedBefore) != tools)
	{
		throw Diagnostics::Error("Scene cook dependencies changed before commit.");
	}
	files.Commit();
}

void CookSceneAssets(const ShowcaseCookPlan& plan, const std::filesystem::path& scratch)
{
	const auto tools = ObserveCookTools({}, plan.observedBefore);
	const auto cache = scratch / "Scenes";
	const auto retained = FindCurrentScenes(plan, tools, cache);
	std::deque<SceneCookItem> stale;
	for (const auto& entry : plan.sceneEntries)
	{
		if (std::ranges::find(retained, &entry) == retained.end())
		{
			stale.push_back({.entry = entry});
		}
	}
	if (stale.empty())
	{
		// An Empty-only workspace still needs the directory lock the runtime reader takes.
		if (plan.sceneEntries.empty())
		{
			const std::filesystem::path roots[]{Filesystem::GetCookedAssetRootPath()};
			const Files::StagedFileSet empty(roots);
		}
		ToolConsole::Progress(std::format("Scene assets up to date ({} selected).", retained.size()));
		return;
	}

	Cooking::RunCookRange(
		"Scenes",
		stale.size(),
		[&](std::size_t index) { PrepareScene(stale[index], plan.observedBefore); },
		[&](std::size_t index) -> const std::filesystem::path& { return stale[index].entry.sourcePath; });

	ToolConsole::Progress("Finalizing scene assets...");
	CommitScenes(plan, stale, retained, tools, cache);
}
