#include "AssetCookerSceneBatch.h"

#include "CookedSceneGenerationWriter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "CookImportedScene.h"
#include "SceneCooker.h"
#include <TaskScheduler_c.h>
#include <memory>
#include <new>

#include <algorithm>
#include <atomic>
#include <exception>
#include <limits>
#include <thread>

struct AssetCookerSceneBatch::Item final
{
	CookedSceneBuild Build;
	std::exception_ptr Failure;
};

struct AssetCookerSceneBatch::BuildRun final
{
	std::span<const AssetCookerSceneEntry> Entries;
	std::vector<Item>& Items;
	const ToolWorkProgressCallback& Progress;
	std::size_t TotalWork;
	std::atomic<std::size_t> Completed{0};
};

bool AssetCookerSceneBatch::Execute(
    std::span<const AssetCookerSceneEntry> sceneEntries,
    std::span<const AssetCookerSceneProduct> products,
    AssetCookerDiagnostics& diagnostics,
    const ToolWorkProgressCallback& progress)
{
	if (sceneEntries.size() > (std::numeric_limits<std::uint32_t>::max)())
	{
		diagnostics.AddError("Scene cook count exceeds task capacity.");
		return false;
	}

	const std::size_t totalWork = sceneEntries.size() + 1;
	if (progress)
	{
		progress({.Action = "Cooking scene assets", .Total = totalWork});
	}
	std::vector<Item> items(sceneEntries.size());
	BuildRun run{sceneEntries, items, progress, totalWork};
	if (!BuildSources(run, diagnostics))
	{
		return false;
	}

	if (progress)
	{
		progress({.Action = "Publishing cooked scene assets", .Completed = sceneEntries.size(), .Total = totalWork});
	}
	const bool bPublished = PublishProducts(products, items, diagnostics);
	if (bPublished && progress)
	{
		progress({.Action = "Cooked scene assets published", .Completed = totalWork, .Total = totalWork});
	}
	return bPublished;
}

std::uint32_t AssetCookerSceneBatch::ResolveWorkerCount() noexcept
{
	const std::uint32_t hardwareThreads = std::max(1u, std::thread::hardware_concurrency());
	return std::clamp(hardwareThreads > 1u ? hardwareThreads - 1u : 1u, 1u, 4u);
}

void AssetCookerSceneBatch::BuildRange(std::uint32_t begin, std::uint32_t end, std::uint32_t, void* argument) noexcept
{
	auto& run = *static_cast<BuildRun*>(argument);
	for (auto index = begin; index < end; ++index)
	{
		auto& item = run.Items[index];
		try
		{
			const auto& entry = run.Entries[index];
			item.Build = CookImportedScene(entry.sourcePath, entry.sourceId);
			if (run.Progress)
			{
				const auto completed = ++run.Completed;
				run.Progress({.Action = "Cooked scene", .Item = entry.sourceId, .Completed = completed, .Total = run.TotalWork});
			}
		}
		catch (...)
		{
			item.Failure = std::current_exception();
		}
	}
}

void AssetCookerSceneBatch::BuildOnWorkers(BuildRun& run, std::uint32_t workers)
{
	auto scheduler = std::unique_ptr<enkiTaskScheduler, decltype(&enkiDeleteTaskScheduler)>(enkiNewTaskScheduler(), enkiDeleteTaskScheduler);
	if (!scheduler)
	{
		throw std::bad_alloc();
	}
	auto config = enkiGetTaskSchedulerConfig(scheduler.get());
	config.numTaskThreadsToCreate = workers - 1;
	config.numExternalTaskThreads = 0;
	char error[256]{};
	if (!enkiTryInitTaskSchedulerWithConfig(scheduler.get(), config, error, sizeof(error)))
	{
		throw Diagnostics::Error(error);
	}

	const auto deleteRange = [&scheduler](enkiTaskSet* task)
	{
		enkiDeleteTaskSet(scheduler.get(), task);
	};
	std::unique_ptr<enkiTaskSet, decltype(deleteRange)> range(enkiCreateTaskSet(scheduler.get(), BuildRange), deleteRange);
	if (!range)
	{
		throw std::bad_alloc();
	}
	enkiSetParamsTaskSet(range.get(), {&run, static_cast<std::uint32_t>(run.Entries.size()), 1, 0});
	enkiAddTaskSet(scheduler.get(), range.get());
	enkiWaitForTaskSet(scheduler.get(), range.get());
}

static void ReportSceneBuildFailure(std::exception_ptr failure, AssetCookerDiagnostics& diagnostics, const std::filesystem::path& sourcePath = {})
{
	try
	{
		std::rethrow_exception(failure);
	}
	catch (const std::exception& error)
	{
		diagnostics.AddError(error.what(), sourcePath);
	}
	catch (...)
	{
		diagnostics.AddError("Unknown scene generation failure.", sourcePath);
	}
}

bool AssetCookerSceneBatch::BuildSources(BuildRun& run, AssetCookerDiagnostics& diagnostics)
{
	if (run.Entries.empty())
	{
		return true;
	}
	try
	{
		const auto workers = ResolveWorkerCount();
		if (workers == 1)
		{
			BuildRange(0, static_cast<std::uint32_t>(run.Entries.size()), 0, &run);
		}
		else
		{
			BuildOnWorkers(run, workers);
		}
	}
	catch (...)
	{
		ReportSceneBuildFailure(std::current_exception(), diagnostics);
		return false;
	}
	bool bSucceeded = true;
	for (std::size_t index = 0; index < run.Items.size(); ++index)
	{
		if (const auto& failure = run.Items[index].Failure)
		{
			ReportSceneBuildFailure(failure, diagnostics, run.Entries[index].sourcePath);
			bSucceeded = false;
		}
	}
	return bSucceeded;
}

bool AssetCookerSceneBatch::PublishProducts(std::span<const AssetCookerSceneProduct> products, const std::vector<Item>& items, AssetCookerDiagnostics& diagnostics)
{
	std::vector<const CookedSceneBuild*> builds;
	builds.reserve(items.size());
	for (const Item& item : items)
	{
		builds.push_back(&item.Build);
	}

	try
	{
		std::vector<PreparedSceneManifest> manifests;
		manifests.reserve(products.size());
		for (const auto& product : products)
		{
			auto& manifest = manifests.emplace_back(PreparedSceneManifest{.sceneAsset = product.sceneAsset});
			for (const auto index : product.sourceIndices)
			{
				SceneCooker::AppendSceneManifest(items[index].Build.manifest, manifest.manifest);
			}
		}
		CookedSceneGenerationWriter::Publish(builds, manifests);
		return true;
	}
	catch (const Diagnostics::Error& error)
	{
		diagnostics.AddError(error.what());
		return false;
	}
}
