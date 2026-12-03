#include "CookProjectContent.h"

#include "../Diagnostics/AssetCookerDiagnostics.h"
#include "../Planning/ProjectCookPlanner.h"
#include "../Dispatch/AssetCookerDispatcher.h"
#include "../Planning/ProjectCookPlan.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

static AssetCookerResult Finish(bool bSucceeded, AssetCookerDiagnostics& diagnostics)
{
	AssetCookerResult result;
	result.exitCode = bSucceeded ? 0 : 1;
	result.diagnostics = diagnostics.ReleaseRecords();
	return result;
}

AssetCookerResult CookProjectContent(const AssetCookerRequest& request)
{
	AssetCookerDiagnostics diagnostics;
	const auto workspaceRoot = Filesystem::FindWorkspaceRoot(request.workspaceRoot);
	if (!workspaceRoot)
	{
		diagnostics.AddError("Sparkle workspace marker was not found. Pass --root with a Sparkle workspace.", request.workspaceRoot);
		return Finish(false, diagnostics);
	}

	const std::optional<std::string_view> expectedToolProfile = ProjectCookPlanner::ResolveToolProfile(request.configuration);
	if (!expectedToolProfile.has_value())
	{
		diagnostics.AddError("Unsupported configuration '" + request.configuration + "'.");
		return Finish(false, diagnostics);
	}
	const std::string_view toolProfile = request.toolProfile.empty() ? *expectedToolProfile : std::string_view(request.toolProfile);
	if (toolProfile != *expectedToolProfile)
	{
		diagnostics.AddError("Tool profile '" + std::string(toolProfile) + "' does not match game profile '" + request.configuration + "'.");
		return Finish(false, diagnostics);
	}

	Filesystem::InitializeContentPaths(*workspaceRoot);
	AssetCookerProjectCookPlan plan;
	if (!ProjectCookPlanner::BuildProjectCookPlan(*workspaceRoot, Filesystem::GetProjectPath(), toolProfile, request.category, plan, diagnostics))
	{
		return Finish(false, diagnostics);
	}
	const bool bSucceeded = DispatchAssetCookPlan(plan, diagnostics);
	return Finish(bSucceeded, diagnostics);
}
