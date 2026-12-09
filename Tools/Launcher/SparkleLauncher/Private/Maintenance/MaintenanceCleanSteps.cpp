#include "Maintenance/MaintenanceCleanSteps.h"

#include "SparkleLauncher/BuildProfileCatalog.h"
#include "SparkleLauncher/SourceDependencyState.h"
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
	// These dependency recipes declare targets in the root build directory.
	static constexpr std::string_view kRootDependencyTargets[]{"cgltf", "imgui", "imgui_sdl3", "imgui_win32", "mikktspace", "spirv_reflect", "stb", "tinyexr"};
	static constexpr std::string_view kRhiDependencyTargets[]{"imgui_d3d12", "imgui_vulkan", "SparkleD3D12MA", "SparkleVMA"};

	static constexpr std::string_view kPrivateNativeLibraries[]{
	    "AssetCookerCore",
	    "CookTaskRange",
	    "MaterialCooker",
	    "MeshCooker",
	    "SceneCooker",
	    "SourceImporters",
	    "SparkleRendererNvidiaStreamlineProviders",
	    "SparkleRHIDiagnostics",
	    "SparkleRHI_D3D12",
	    "SparkleRHI_Vulkan",
	    "SparkleTasks",
	    "TextureCookShared",
	    "ToolSupport"};

	static constexpr std::string_view
	    kOtherDependencyLibraries[]{"DirectXTex", "enkiTS", "ozz_animation", "ozz_animation_offline", "ozz_base", "SDL3", "SDL3-static", "SDL_uclibc", "spdlog", "TextureCookerMiniz", "zlibstatic"};

	static MaintenanceCleanStep& AddOutput(std::vector<MaintenanceCleanStep>& steps, std::filesystem::path path)
	{
		auto label = path.filename().string();
		return steps.emplace_back(std::move(label), std::move(path));
	}

	static void AddDependencyObjects(std::vector<MaintenanceCleanStep>& steps, const std::filesystem::path& build, std::span<const std::string_view> targets)
	{
		for (const auto target : targets)
		{
			const auto directory = std::string(target) + ".dir";
			AddOutput(steps, build / directory);
			AddOutput(steps, build / "CMakeFiles" / directory);
		}
	}

	static bool IsDependencyLibrary(std::string_view stem)
	{
		return std::ranges::find(kRootDependencyTargets, stem) != std::end(kRootDependencyTargets) || std::ranges::find(kRhiDependencyTargets, stem) != std::end(kRhiDependencyTargets)
		    || std::ranges::find(kOtherDependencyLibraries, stem) != std::end(kOtherDependencyLibraries) || stem.starts_with("assimp-vc") || stem.starts_with("libboost_");
	}

	static void AddPrivateLibraries(std::vector<MaintenanceCleanStep>& steps, const std::filesystem::path& build, bool bThirdParty)
	{
		for (const auto& profile : GetBuildProfileCatalog())
		{
			const auto directory = build / "private/lib" / profile.Name;
			std::error_code error;
			for (std::filesystem::directory_iterator entry(directory, error), end; !error && entry != end; entry.increment(error))
			{
				const auto extension = entry->path().extension();
				if (extension != ".lib" && extension != ".pdb" && extension != ".exp")
				{
					continue;
				}
				const auto stem = entry->path().stem().string();
				const bool bSelected = bThirdParty ? IsDependencyLibrary(stem) : std::ranges::find(kPrivateNativeLibraries, stem) != std::end(kPrivateNativeLibraries);
				if (bSelected)
				{
					AddOutput(steps, entry->path());
				}
			}
		}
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
		auto& cmakeFiles = AddOutput(steps, build / "CMakeFiles");
		for (const auto target : kRootDependencyTargets)
		{
			cmakeFiles.PreservedPaths.push_back(build / "CMakeFiles" / (std::string(target) + ".dir"));
		}
		for (const auto* name :
		    {"CMakeCache.txt", "cmake_install.cmake", "compile_commands.json", ".cmake/api/v1/reply", ".ninja_deps", ".ninja_log", "Projects", "Tools", "private/SourceDependencyAdmission.cmake"})
		{
			AddOutput(steps, build / name);
		}
		AddNinjaBuildGraphs(steps, build);

		const auto launcherBuild = outputs.LauncherBuildDirectory();
		AddOutput(steps, launcherBuild).PreservedPaths.push_back(launcherBuild / "_deps");

		auto& engine = AddOutput(steps, build / "Engine");
		for (const auto target : kRhiDependencyTargets)
		{
			const auto directory = std::string(target) + ".dir";
			engine.PreservedPaths.push_back(build / "Engine/RHI" / directory);
			engine.PreservedPaths.push_back(build / "Engine/RHI/CMakeFiles" / directory);
		}
		AddPrivateLibraries(steps, build, false);
	}

	static void AddNativeProducts(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs)
	{
		AddOutput(steps, Filesystem::ShowcaseDirectory(outputs.ProductRoot) / "Binaries");
		const auto runtime = outputs.ProductRoot / "Engine/Binaries";
		const auto libraries = outputs.ProductRoot / "libraries";
		AddOutput(steps, runtime).PreservedPaths.push_back(runtime / "enkiTS");
		AddOutput(steps, libraries).PreservedPaths.push_back(libraries / "runtime-support/enkiTS");
		for (const auto* tool : {"SparkleLauncher", "AssetCooker", "TextureCooker", "ShaderCompiler"})
		{
			AddOutput(steps, outputs.ProductRoot / "Tools" / tool / "Binaries");
		}
		AddOutput(steps, outputs.SymbolsRoot / "launcher");
		AddOutput(steps, outputs.SymbolsRoot / "projects");
		AddOutput(steps, outputs.SymbolsRoot / "runtime-support").PreservedPaths.push_back(outputs.SymbolsRoot / "runtime-support/enkiTS");
		AddOutput(steps, outputs.SymbolsRoot / "tools");
	}

	static void AddThirdPartyOutputs(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs, bool bNativeIncluded)
	{
		const auto& build = outputs.BuildRoot;
		for (const auto& dependency : GetSourceDependencies())
		{
			const auto& name = dependency.CacheDirectoryName;
			if (!dependency.ExpectedGitRevision.empty() && name.ends_with("-src"))
			{
				const auto buildName = name.substr(0, name.size() - 4) + "-build";
				AddOutput(steps, build / "_deps" / buildName);
				AddOutput(steps, outputs.LauncherBuildDirectory() / "_deps" / buildName);
			}
		}
		AddDependencyObjects(steps, build, kRootDependencyTargets);
		AddDependencyObjects(steps, build / "Engine/RHI", kRhiDependencyTargets);
		AddPrivateLibraries(steps, build, true);
		AddOutput(steps, build / "private/runtime");
		AddOutput(steps, outputs.ProductRoot / "Engine/Binaries/enkiTS");
		AddOutput(steps, outputs.ProductRoot / "libraries/runtime-support/enkiTS");
		AddOutput(steps, outputs.SymbolsRoot / "runtime-support/enkiTS");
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
