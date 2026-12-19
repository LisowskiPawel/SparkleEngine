#include "CookShowcaseContent.h"

#include "Cooking/AssetCookStages.h"
#include "Planning/CookDependencies.h"
#include "ToolOutputPaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"

#include <exception>

AssetCookerResult CookShowcaseContent(const AssetCookerRequest& request)
{
	try
	{
		if (request.workspaceRoot.empty())
		{
			throw Diagnostics::Error("--root requires a nonempty Sparkle workspace path.");
		}
		const auto workspaceRoot = Filesystem::FindWorkspaceRoot(request.workspaceRoot);
		if (!workspaceRoot)
		{
			throw Diagnostics::Error("Sparkle workspace marker was not found from '" + request.workspaceRoot.string() + "'. Pass --root with a Sparkle workspace.");
		}

		SparkleTools::InitializeShowcasePaths(*workspaceRoot);
		const auto plan = BuildShowcaseCookPlan(Filesystem::GetProjectPath(), CookObservationTime());
		const auto tools = SparkleTools::ResolveToolOutputPaths(*workspaceRoot);
		const auto scratch = tools.ToolScratchDirectory("AssetCooker", request.toolProfile);
		if (request.scope == AssetCookScope::Textures)
		{
			const auto worker = tools.ToolTargetOutputs("TextureCooker", request.toolProfile).BinaryDirectory / "TextureCooker.exe";
			return {.exitCode = CookTextures(plan, scratch, worker) ? 0 : 1};
		}
		CookSceneAssets(plan, scratch);
		return {};
	}
	catch (const std::exception& error)
	{
		return {1, error.what()};
	}
	catch (...)
	{
		return {1, "Unknown asset cook failure."};
	}
}
