#include "Cooking/AssetCookStages.h"

#include "CookImportedScene.h"
#include "CookTaskRange.h"
#include "CookedSceneBuild.h"
#include "CookedSceneGenerationWriter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileSetCommit.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Planning/CookDependencies.h"
#include "SourceSceneImporter.h"
#include "ToolWorkProgressWriter.h"

#include <algorithm>
#include <atomic>
#include <exception>
#include <iostream>

struct SceneCookItem final
{
	CookedSceneBuild build;
	CookFiles inputs;
	std::vector<std::filesystem::path> textures;
	std::exception_ptr failure;
	bool bCurrent = false;
};

struct SceneCookRun final
{
	const ShowcaseCookPlan& plan;
	std::span<const std::size_t> sources;
	std::span<SceneCookItem> items;
	ToolWorkProgressWriter& progress;
	std::atomic<std::size_t> completed{0};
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
	if (!dependencies || dependencies->tools != tools || !CookInputsCurrent(dependencies->inputs))
	{
		return false;
	}
	return dependencies->inputs.contains(CookDependencyPath(entry.levelPath)) && dependencies->inputs.contains(CookDependencyPath(entry.sourcePath))
	    && dependencies->products.contains(Paths::Normalize(Paths::CookedSceneAsset(entry.sceneAsset)))
	    && std::ranges::all_of(dependencies->products, [&](const auto& product) { return CookProductCurrent(product.first, *dependencies); })
	    && std::ranges::all_of(dependencies->textureSources, [](const auto& texture) { return ObserveCookFile(texture.first).changed != 0; });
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

static void CookSceneRange(std::uint32_t begin, std::uint32_t end, std::uint32_t, void* context) noexcept
{
	auto& run = *static_cast<SceneCookRun*>(context);
	for (auto index = begin; index < end; ++index)
	{
		const auto sourceIndex = run.sources[index];
		auto& item = run.items[sourceIndex];
		try
		{
			const auto& entry = run.plan.sceneEntries[sourceIndex];
			auto imported = ImportSourceScene(entry.sourcePath, entry.requiredAnimation);
			item.inputs = ObserveSceneInputs(imported, run.plan.observedBefore);
			for (const auto& material : imported.materials)
			{
				for (const auto& texture : material.textureSources)
				{
					item.textures.push_back(texture.sourcePath);
				}
			}
			item.build = CookImportedScene(imported, entry.sourceId);
			const auto completed = ++run.completed;
			run.progress.Report("Cooking scene assets", completed, run.sources.size() + 1);
		}
		catch (...)
		{
			item.failure = std::current_exception();
		}
	}
}

static CookDependencies StageScene(const ShowcaseCookPlan& plan, const AssetCookerSceneEntry& entry, SceneCookItem& item, std::vector<Files::FilePublication>& publication)
{
	CookDependencies dependencies;
	const auto catalog = CookDependencyPath(plan.projectRoot / "Levels.catalog");
	dependencies.inputs.emplace(catalog, plan.inputs.at(catalog));
	const auto level = CookDependencyPath(entry.levelPath);
	dependencies.inputs.emplace(level, plan.inputs.at(level));
	dependencies.inputs.merge(item.inputs);
	for (const auto& texture : item.textures)
	{
		const auto path = CookDependencyPath(texture);
		const auto [position, inserted] = dependencies.textureSources.try_emplace(path);
		if (inserted)
		{
			position->second = ObserveCookFile(path);
			if (position->second.changed == 0)
			{
				throw Diagnostics::Error("Scene texture disappeared before publication: " + path.string());
			}
		}
	}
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
		const auto commit = Files::FileSetCommit::OpenFromEnvironment();
		publisher.Publish(commit.get());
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
		}
		return;
	}

	ToolWorkProgressWriter progress(std::cout);
	const auto totalWork = sources.size() + 1;
	progress.Report("Cooking scene assets", 0, totalWork);
	SceneCookRun run{plan, sources, items, progress};
	Cooking::RunCookRange(sources.size(), Cooking::CookWorkerCount(), CookSceneRange, &run);

	for (const auto index : sources)
	{
		if (items[index].failure)
		{
			RethrowScenePreparationFailure(items[index].failure, plan.sceneEntries[index].sourcePath);
		}
	}

	progress.Report("Publishing cooked scene assets", sources.size(), totalWork);
	PublishScenes(plan, items, tools, cache);
	progress.Report("Publishing cooked scene assets", totalWork, totalWork);
}
