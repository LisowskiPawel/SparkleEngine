#include "Gui/Operations/LauncherOperationAccess.h"

#include "Gui/Operations/LauncherOperationRequest.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolOutputPaths.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

namespace SparkleLauncher
{
	static constexpr unsigned kBuildTree = 1u << 0;
	static constexpr unsigned kProducts = 1u << 1;
	static constexpr unsigned kCookTools = 1u << 2;
	static constexpr unsigned kCooked = 1u << 3;
	static constexpr unsigned kLevelSources = 1u << 4;
	static constexpr unsigned kRunLog = 1u << 5;

	bool Conflicts(OperationAccess first, OperationAccess second)
	{
		return (first.Writes & (second.Reads | second.Writes)) != 0 || (second.Writes & first.Reads) != 0;
	}

	static OperationAccess CleanAccess(const MaintenanceOperationPlan& plan)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(plan.WorkspaceRoot);
		const auto cooked = Filesystem::ShowcaseCookedDirectory(outputs.ProductRoot);
		if (plan.bClearLevelSelection)
		{
			return {.Writes = kLevelSources};
		}
		unsigned writes = 0;
		for (const auto& step : plan.Steps)
		{
			const auto& path = step.DestructivePath;
			const bool bBuildPath = Paths::IsUnderRoot(path, outputs.BuildRoot) || Paths::IsUnderRoot(outputs.BuildRoot, path);
			if (bBuildPath)
			{
				writes |= kBuildTree;
			}
			else if (Paths::IsUnderRoot(outputs.ProductRoot, path))
			{
				writes |= kProducts | kCookTools | kCooked;
			}
			else if (Paths::IsUnderRoot(path, cooked))
			{
				writes |= kCooked;
			}
			else if (Paths::IsUnderRoot(path, outputs.ProductRoot / "Tools"))
			{
				writes |= kCookTools;
			}
			else
			{
				writes |= kProducts;
			}
		}
		return {.Writes = writes};
	}

	static OperationAccess BuildAccess(const BuildWorkspaceOperationRequest& request, std::string_view id)
	{
		unsigned writes = kBuildTree;
		if (id == "workspace.build.editor" || id == "workspace.build.game"
		    || (id == "workspace.build" && (HasSelectedBuildScope(request, BuildWorkspaceScope::Editor) || HasSelectedBuildScope(request, BuildWorkspaceScope::Game))))
		{
			writes |= kProducts;
		}
		if (id == "cook.tools.prepare" || (id == "workspace.build" && HasSelectedBuildScope(request, BuildWorkspaceScope::CookTools)))
		{
			writes |= kCookTools;
		}
		return {.Writes = writes};
	}

	OperationAccess ResolveOperationAccess(const LauncherOperationRequest& request)
	{
		if (request.ConfirmedClean)
		{
			return CleanAccess(*request.ConfirmedClean);
		}
		if (const auto* build = std::get_if<BuildWorkspaceOperationRequest>(&request.Inputs))
		{
			return BuildAccess(*build, request.OperationId.toStdString());
		}
		if (std::holds_alternative<CookOperationRequest>(request.Inputs))
		{
			return {.Reads = kCookTools | kLevelSources, .Writes = kCooked};
		}
		if (std::holds_alternative<LevelOperationRequest>(request.Inputs))
		{
			return {.Writes = kLevelSources};
		}
		if (std::holds_alternative<LevelRunOperationRequest>(request.Inputs))
		{
			return {.Reads = kProducts | kCooked | kLevelSources, .Writes = kRunLog};
		}
		return {};
	}

}
