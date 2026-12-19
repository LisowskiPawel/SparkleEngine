#include "Cooking/AssetCookStages.h"

#include "CookImportedScene.h"
#include "CookTaskRange.h"
#include "CookedSceneBuild.h"
#include "CookedSceneGenerationWriter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Planning/CookDependencies.h"
#include "SourceSceneImporter.h"
#include "ToolConsole.h"

#include <algorithm>
#include <format>

struct SceneCookItem final
{
	CookedSceneBuild build;
	CookFiles inputs;
	bool bCurrent = false;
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

static void ObserveAcceptedScenes(std::span<SceneCookItem> items, const ShowcaseCookPlan& plan, const CookFiles& tools, const std::filesystem::path& cache)
{
	try
	{
		const Files::FileSetReadScope dependencies(cache);
		const Files::FileSetReadScope assets(Filesystem::GetCookedAssetRootPath());
		for (std::size_t index = 0; index < items.size(); ++index)
		{
			items[index].bCurrent = SceneCurrent(plan.sceneEntries[index], tools, cache);
		}
	}
	catch (const Diagnostics::Error&)
	{
		// A missing or busy accepted set cannot be reused.
	}
}

static void PrepareScene(const AssetCookerSceneEntry& entry, std::uint64_t observedBefore, SceneCookItem& item)
{
	auto imported = ImportSourceScene(entry.sourcePath, entry.requiredAnimation);
	item.inputs = ObserveSceneInputs(imported, observedBefore);
	for (const auto& material : imported.materials)
	{
		for (const auto& texture : material.textureSources)
		{
			const auto path = CookDependencyPath(texture.sourcePath);
			const auto [position, bInserted] = item.inputs.try_emplace(path);
			if (bInserted)
			{
				position->second = ObserveCookFile(path);
			}
			const auto changeTime = position->second.changed;
			if (changeTime == 0 || changeTime > observedBefore)
			{
				throw Diagnostics::Error("Scene texture is missing or changed during preparation: " + path.string());
			}
		}
	}
	item.build = CookImportedScene(imported, entry.sourceId);
}

static CookDependencies StageScene(const ShowcaseCookPlan& plan, const AssetCookerSceneEntry& entry, SceneCookItem& item, std::vector<Files::FilePublication>& publication)
{
	CookDependencies dependencies;
	const auto catalog = CookDependencyPath(plan.projectRoot / "Levels.catalog");
	dependencies.inputs.emplace(catalog, plan.inputs.at(catalog));
	const auto level = CookDependencyPath(entry.levelPath);
	dependencies.inputs.emplace(level, plan.inputs.at(level));
	dependencies.inputs.merge(item.inputs);
	const auto firstOutput = publication.size();
	CookedSceneGenerationWriter::Stage(item.build, entry.sceneAsset, publication);
	RecordCookOutputs(dependencies, std::span(publication).subspan(firstOutput));
	return dependencies;
}

static void PublishScenes(const ShowcaseCookPlan& plan, std::span<SceneCookItem> items, const CookFiles& tools, const std::filesystem::path& cache)
{
	const std::filesystem::path roots[]{Filesystem::GetCookedAssetRootPath(), cache};
	Files::FileSetPublisher publisher(roots);
	std::vector<Files::FilePublication> publication;
	auto inputs = plan.inputs;
	try
	{
		for (std::size_t index = 0; index < items.size(); ++index)
		{
			auto& item = items[index];
			const auto& entry = plan.sceneEntries[index];
			if (item.bCurrent)
			{
				continue;
			}
			auto dependencies = StageScene(plan, entry, item, publication);
			dependencies.tools = tools;
			const auto accepted = SceneDependencyPath(entry, cache);
			const auto staged = Files::BuildTemporaryPath(accepted, ".cook-dependencies");
			publication.push_back({staged, accepted});
			WriteCookDependencies(staged, dependencies);
			inputs.merge(dependencies.inputs);
		}

		for (std::size_t index = 0; index < items.size(); ++index)
		{
			if (items[index].bCurrent && !SceneCurrent(plan.sceneEntries[index], tools, cache))
			{
				throw Diagnostics::Error("A retained scene changed before publication.");
			}
		}
		if (!CookInputsCurrent(inputs) || ObserveCookTools({}, plan.observedBefore) != tools)
		{
			throw Diagnostics::Error("Scene cook dependencies changed before publication.");
		}
		publisher.Admit(publication);
		publisher.Publish();
	}
	catch (...)
	{
		for (const auto& file : publication)
		{
			Files::CleanupTemporaryFile(file.StagedPath);
		}
		throw;
	}
}

void CookSceneAssets(const ShowcaseCookPlan& plan, const std::filesystem::path& scratch)
{
	const auto tools = ObserveCookTools({}, plan.observedBefore);
	const auto cache = scratch / "Scenes";
	std::vector<SceneCookItem> items(plan.sceneEntries.size());
	ObserveAcceptedScenes(items, plan, tools, cache);
	std::vector<std::size_t> sources;
	for (std::size_t index = 0; index < items.size(); ++index)
	{
		if (!items[index].bCurrent)
		{
			sources.push_back(index);
		}
	}
	if (sources.empty())
	{
		// An Empty-only workspace still needs a publication lock for the runtime reader.
		if (plan.sceneEntries.empty())
		{
			const std::filesystem::path roots[]{Filesystem::GetCookedAssetRootPath()};
			const Files::FileSetPublisher empty(roots);
			ToolConsole::Progress("No scene assets selected.");
			return;
		}
		ToolConsole::Progress(std::format("Scene assets up to date ({} selected).", items.size()));
		return;
	}

	Cooking::RunCookRange(
	    "Scenes prepared",
	    sources.size(),
	    Cooking::CookWorkerCount(),
	    [&](std::size_t index)
	    {
		    const auto source = sources[index];
		    PrepareScene(plan.sceneEntries[source], plan.observedBefore, items[source]);
	    },
	    [&](std::size_t index) -> const std::filesystem::path& { return plan.sceneEntries[sources[index]].sourcePath; });

	ToolConsole::Progress("Finalizing scene assets...");
	PublishScenes(plan, items, tools, cache);
}
