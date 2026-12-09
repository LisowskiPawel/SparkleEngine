#include "Maintenance/MaintenanceCleanSteps.h"

#include "SparkleLauncher/BuildProfileCatalog.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolOutputPaths.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

#include <algorithm>
#include <system_error>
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

	static void AddNativeBuildOutputs(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs)
	{
		const auto& build = outputs.BuildRoot;
		for (const auto* name : {"CMakeCache.txt",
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
		AddOutput(steps, launcherBuild).PreservedPaths.push_back(SparkleTools::ThirdPartyBuildDirectory(launcherBuild));
	}

	static void AddNativeProducts(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs)
	{
		AddOutput(steps, Filesystem::ShowcaseDirectory(outputs.ProductRoot) / "Binaries");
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
		AddOutput(steps, SparkleTools::ThirdPartyBuildDirectory(outputs.LauncherBuildDirectory()));
		if (!bNativeIncluded)
		{
			// Reconfigure before building against regenerated dependency headers and subprojects.
			AddNinjaBuildGraphs(steps, build);
			AddNinjaBuildGraphs(steps, outputs.LauncherBuildDirectory());
		}
	}

	static std::vector<MaintenanceCleanStep> BuildRequestedCleanSteps(const MaintenanceOperationRequest& request)
	{
		std::vector<MaintenanceCleanStep> steps;
		for (const auto& target : request.RequestedCleanTargets)
		{
			steps.push_back({"Clean " + target.DisplayName, target.Path, target.Detail, {}});
		}
		return steps;
	}

	static void AddLocalCMakeBuildDirectories(std::vector<MaintenanceCleanStep>& steps, const std::filesystem::path& workspaceRoot)
	{
		std::error_code error;
		for (std::filesystem::directory_iterator entry(workspaceRoot, error), end; !error && entry != end; entry.increment(error))
		{
			if (entry->path().filename().wstring().starts_with(L"cmake-build-") && entry->is_directory(error))
			{
				AddOutput(steps, entry->path());
			}
			if (error)
			{
				break;
			}
		}
		if (error)
		{
			throw Diagnostics::Error("Could not enumerate workspace build directories: " + error.message());
		}
	}

	static std::vector<MaintenanceCleanStep> BuildAllWorkspaceCleanSteps(const std::filesystem::path& workspaceRoot)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot, "");
		std::vector<MaintenanceCleanStep> steps;
		AddOutput(steps, outputs.BuildRoot);
		AddOutput(steps, outputs.ArtifactRoot);
		AddOutput(steps, outputs.DependencyCacheRoot);
		AddLocalCMakeBuildDirectories(steps, workspaceRoot);
		return steps;
	}

	static std::vector<MaintenanceCleanStep> BuildSelectedScopeCleanSteps(const MaintenanceOperationRequest& request)
	{
		const auto outputs = SparkleTools::ResolveToolOutputPaths(request.WorkspaceRoot);
		const auto& scopes = request.RequestedCleanScopes;
		std::vector<MaintenanceCleanStep> steps;
		if (std::ranges::find(scopes, CleanScope::Content) != scopes.end())
		{
			AddOutput(steps, Filesystem::ShowcaseCookedDirectory(outputs.ProductRoot));
		}
		const bool bNative = std::ranges::find(scopes, CleanScope::NativeCompilation) != scopes.end();
		if (bNative)
		{
			AddNativeBuildOutputs(steps, outputs);
			AddNativeProducts(steps, outputs);
		}
		if (std::ranges::find(scopes, CleanScope::ThirdPartyCompilation) != scopes.end())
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
		if (request.bCleanLevelContent || !request.RequestedCleanTargets.empty())
		{
			return BuildRequestedCleanSteps(request);
		}

		const auto& scopes = request.RequestedCleanScopes;
		const bool bCleanAll = std::ranges::find(scopes, CleanScope::All) != scopes.end();
		auto steps = bCleanAll ? BuildAllWorkspaceCleanSteps(request.WorkspaceRoot) : BuildSelectedScopeCleanSteps(request);
		PreserveRunningLauncher(steps);
		return steps;
	}
}
