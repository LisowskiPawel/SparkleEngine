#pragma once

#include "Diagnostics/AssetCookerDiagnostics.h"
#include "Planning/ProjectCookPlan.h"
#include "ToolWorkProgressEvent.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

class AssetCookerSceneBatch final
{
public:
	static bool Execute(
	    std::span<const AssetCookerSceneEntry> sceneEntries,
	    std::span<const AssetCookerSceneProduct> products,
	    AssetCookerDiagnostics& diagnostics,
	    const ToolWorkProgressCallback& progress);

private:
	struct Item;
	struct BuildRun;

	static std::uint32_t ResolveWorkerCount() noexcept;
	static void BuildRange(std::uint32_t begin, std::uint32_t end, std::uint32_t thread, void* argument) noexcept;
	static void BuildOnWorkers(BuildRun& run, std::uint32_t workers);
	static bool BuildSources(BuildRun& run, AssetCookerDiagnostics& diagnostics);
	static bool PublishProducts(std::span<const AssetCookerSceneProduct> products, const std::vector<Item>& items, AssetCookerDiagnostics& diagnostics);
};
