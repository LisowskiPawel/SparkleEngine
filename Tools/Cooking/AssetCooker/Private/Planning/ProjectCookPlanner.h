#pragma once

#include "Api/AssetCookerTypes.h"
#include "../Diagnostics/AssetCookerDiagnostics.h"
#include "ProjectCookPlan.h"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class ProjectCookPlanner final
{
public:
	static std::optional<std::string_view> ResolveToolProfile(std::string_view configuration) noexcept;
	static bool BuildProjectCookPlan(
	    const std::filesystem::path& workspaceRoot,
	    const std::filesystem::path& projectRoot,
	    std::string_view toolProfile,
	    AssetCookerCategory category,
	    AssetCookerProjectCookPlan& outPlan,
	    AssetCookerDiagnostics& diagnostics);

private:
	static bool CategoryNeedsScenes(AssetCookerCategory category) noexcept;
	static void AddPlanSteps(AssetCookerCategory category, std::vector<AssetCookerPlanStep>& outSteps);
	static bool CollectSceneProducts(AssetCookerProjectCookPlan& plan, AssetCookerDiagnostics& diagnostics);
};
