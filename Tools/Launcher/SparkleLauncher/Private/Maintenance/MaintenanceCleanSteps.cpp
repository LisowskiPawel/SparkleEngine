#include "Maintenance/MaintenanceCleanSteps.h"

#include "SparkleLauncher/BuildProfileCatalog.h"
#include "SparkleLauncher/SourceDependencyState.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "ToolOutputPaths.h"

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

	static void AddNativeBuildOutputs(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs)
	{
		const auto& build = outputs.BuildRoot;
		auto& cmakeFiles = AddOutput(steps, build / "CMakeFiles");
		for (const auto target : kRootDependencyTargets)
		{
			cmakeFiles.PreservedPaths.push_back(build / "CMakeFiles" / (std::string(target) + ".dir"));
		}
		for (const auto* name :
		    {"CMakeCache.txt", "cmake_install.cmake", "build.ninja", ".ninja_deps", ".ninja_log", "Sparkle.slnx", "Sparkle.sln", "Projects", "Tools", "private/SourceDependencyAdmission.cmake", "x64"})
		{
			AddOutput(steps, build / name);
		}
		const auto launcherBuild = outputs.LauncherBuildDirectory();
		AddOutput(steps, launcherBuild).PreservedPaths.push_back(launcherBuild / "_deps");

		auto& engine = AddOutput(steps, build / "Engine");
		for (const auto target : kRhiDependencyTargets)
		{
			const auto directory = std::string(target) + ".dir";
			engine.PreservedPaths.push_back(build / "Engine/RHI" / directory);
			engine.PreservedPaths.push_back(build / "Engine/RHI/CMakeFiles" / directory);
		}
		for (const auto& profile : GetBuildProfileCatalog())
		{
			AddOutput(steps, build / ("build-" + profile.Name + ".ninja"));
		}
		AddPrivateLibraries(steps, build, false);
	}

	static void AddNativeProducts(std::vector<MaintenanceCleanStep>& steps, const SparkleTools::ToolOutputPaths& outputs, std::string_view contentId)
	{
		if (!contentId.empty())
		{
			AddOutput(steps, outputs.ProjectArtifactRoot / contentId / "Binaries");
		}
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
			// Recipes generate headers and subprojects inside their binary directories.
			AddOutput(steps, build / "CMakeFiles/generate.stamp");
			AddOutput(steps, build / "build.ninja");
			AddOutput(steps, outputs.LauncherBuildDirectory() / "CMakeFiles/generate.stamp");
			AddOutput(steps, outputs.LauncherBuildDirectory() / "build.ninja");
		}
	}

	std::vector<MaintenanceCleanStep> BuildMaintenanceCleanSteps(const MaintenanceOperationRequest& request)
	{
		std::vector<MaintenanceCleanStep> steps;
		if (request.bCleanLevelContent || !request.RequestedCleanTargets.empty())
		{
			for (const auto& target : request.RequestedCleanTargets)
			{
				steps.push_back({"Clean " + target.DisplayName, target.Path, target.Detail, {}});
			}
			return steps;
		}

		const auto outputs = SparkleTools::ResolveToolOutputPaths(request.WorkspaceRoot);
		const auto& scopes = request.RequestedCleanScopes;
		const bool bAll = std::ranges::find(scopes, CleanScope::All) != scopes.end();
		if (bAll || std::ranges::find(scopes, CleanScope::Content) != scopes.end())
		{
			AddOutput(steps, outputs.CookedProjectDirectory(request.ContentId));
			AddOutput(steps, outputs.SharedCookedProjectDirectory());
		}
		const bool bNative = bAll || std::ranges::find(scopes, CleanScope::NativeCompilation) != scopes.end();
		if (bNative)
		{
			AddNativeBuildOutputs(steps, outputs);
			AddNativeProducts(steps, outputs, request.ContentId);
		}
		if (bAll || std::ranges::find(scopes, CleanScope::ThirdPartyCompilation) != scopes.end())
		{
			AddThirdPartyOutputs(steps, outputs, bNative);
		}

		const auto runningLauncher = Filesystem::GetExecutablePath().parent_path();
		if (Paths::IsUnderRoot(runningLauncher, outputs.LauncherTargetOutputs("").BinaryDirectory.parent_path()))
		{
			for (auto& step : steps)
			{
				if (Paths::IsUnderRoot(runningLauncher, step.DestructivePath))
				{
					step.PreservedPaths.push_back(runningLauncher);
				}
			}
		}
		return steps;
	}
}
