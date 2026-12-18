#include "Maintenance/MaintenanceCleanSteps.h"

#include "SparkleLauncher/BuildProfileCatalog.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolOutputPaths.h"

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	static MaintenanceCleanStep& AddOutput(std::vector<MaintenanceCleanStep>& steps, std::filesystem::path path)
	{
		auto label = path.filename().string();
		return steps.emplace_back(std::move(label), std::move(path));
	}

	static void AddNinjaBuildGraphs(std::vector<MaintenanceCleanStep>& steps, const std::filesystem::path& build)
	{
		AddOutput(steps, build / "build.ninja");
		for (const auto& profile : GetBuildProfileCatalog())
		{
			AddOutput(steps, build / ("build-" + profile.Name + ".ninja"));
		}
	}

	static void AddNativeBuildOutputs(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs, bool bThirdPartyIncluded)
	{
		const auto& build = outputs.BuildRoot;
		for (const auto* name :
		    {"CMakeCache.txt",
		        "CMakeFiles",
		        "cmake_install.cmake",
		        "compile_commands.json",
		        ".cmake/api/v1/reply",
		        ".ninja_deps",
		        ".ninja_log",
		        "Engine",
		        "Projects",
		        "Tools",
		        "private/lib",
		        "private/runtime",
		        "private/SourceDependencyAdmission.cmake"})
		{
			AddOutput(steps, build / name);
		}
		AddNinjaBuildGraphs(steps, build);

		const auto launcherBuild = outputs.LauncherBuildDirectory();
		auto& launcher = AddOutput(steps, launcherBuild);
		if (!bThirdPartyIncluded)
		{
			launcher.PreservedPaths.push_back(SparkleTools::ThirdPartyBuildDirectory(launcherBuild));
		}
	}

	static void AddNativeProducts(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs)
	{
		AddOutput(steps, SparkleTools::ShowcaseDirectory(outputs.ProductRoot) / "Binaries");
		AddOutput(steps, outputs.ProductRoot / "Engine/Binaries");
		AddOutput(steps, outputs.ProductRoot / "libraries");
		AddOutput(steps, outputs.ProductRoot / "Tools");
		AddOutput(steps, outputs.SymbolsRoot / "launcher");
		AddOutput(steps, outputs.SymbolsRoot / "projects");
		AddOutput(steps, outputs.SymbolsRoot / "runtime-support");
		AddOutput(steps, outputs.SymbolsRoot / "tools");
	}

	static void AddThirdPartyOutputs(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs, bool bNativeIncluded)
	{
		const auto& build = outputs.BuildRoot;
		AddOutput(steps, SparkleTools::ThirdPartyBuildDirectory(build));
		if (!bNativeIncluded)
		{
			AddOutput(steps, SparkleTools::ThirdPartyBuildDirectory(outputs.LauncherBuildDirectory()));
			// Reconfigure before building against regenerated dependency headers and subprojects.
			AddNinjaBuildGraphs(steps, build);
			AddNinjaBuildGraphs(steps, outputs.LauncherBuildDirectory());
		}
	}

	static std::vector<MaintenanceCleanStep> BuildSelectedScopeCleanSteps(const MaintenanceOperationRequest& request)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(request.WorkspaceRoot);
		const auto& scopes = request.RequestedCleanScopes;
		std::vector<MaintenanceCleanStep> steps;
		const bool bAll = std::ranges::find(scopes, CleanScope::All) != scopes.end();
		if (bAll || std::ranges::find(scopes, CleanScope::Content) != scopes.end())
		{
			AddOutput(steps, SparkleTools::ShowcaseCookedDirectory(outputs.ProductRoot));
		}
		const bool bNative = bAll || std::ranges::find(scopes, CleanScope::NativeCompilation) != scopes.end();
		const bool bThirdParty = bAll || std::ranges::find(scopes, CleanScope::ThirdPartyCompilation) != scopes.end();
		if (bNative)
		{
			AddNativeBuildOutputs(steps, outputs, bThirdParty);
			AddNativeProducts(steps, outputs);
		}
		if (bThirdParty)
		{
			AddThirdPartyOutputs(steps, outputs, bNative);
		}
		return steps;
	}

	static void PreserveRunningLauncher(std::vector<MaintenanceCleanStep>& steps)
	{
		const auto runningLauncher = Filesystem::GetExecutablePath().parent_path();
		for (auto& step : steps)
		{
			if (Paths::IsUnderRoot(runningLauncher, step.DestructivePath))
			{
				step.PreservedPaths.push_back(runningLauncher);
			}
		}
	}

	std::vector<MaintenanceCleanStep> BuildMaintenanceCleanSteps(const MaintenanceOperationRequest& request)
	{
		if (request.bCleanLevelContent)
		{
			return BuildLevelCleanPaths(SparkleTools::ShowcaseDirectory(request.WorkspaceRoot));
		}
		auto steps = BuildSelectedScopeCleanSteps(request);
		PreserveRunningLauncher(steps);
		return steps;
	}
}
