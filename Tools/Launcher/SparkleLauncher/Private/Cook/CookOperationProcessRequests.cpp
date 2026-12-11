#include "Cook/CookOperationProcessRequests.h"
#include "Core/Public/Strings/StringUtils.h"

#include "Core/Public/Paths/FileSystemPaths.h"

#include "Workspace/LauncherProductPaths.h"
#include "Workspace/LauncherStatePaths.h"

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	static bool IncludesCookScope(const CookOperationPlan& plan, CookWorkspaceScope scope)
	{
		switch (plan.Kind)
		{
			case CookOperationKind::CookWorkspace:
				return std::find(plan.Request.SelectedScopes.begin(), plan.Request.SelectedScopes.end(), scope) != plan.Request.SelectedScopes.end();
			case CookOperationKind::CookShaders:
				return scope == CookWorkspaceScope::Shaders;
			case CookOperationKind::BuildTextures:
				return scope == CookWorkspaceScope::Textures;
			case CookOperationKind::BuildSceneAssets:
				return scope == CookWorkspaceScope::SceneAssets;
			case CookOperationKind::CookAllAssets:
				return true;
		}
		return false;
	}

	static void AppendCommonShaderCompilerArguments(const CookOperationPlan& plan, std::vector<std::string>& arguments)
	{
		if (plan.Request.bShaderEnableDebugInfo)
		{
			arguments.push_back("--debug-info");
		}
		if (!plan.Request.bShaderEnableOptimizations)
		{
			arguments.push_back("--disable-optimizations");
		}
		arguments.push_back("--warnings-as-errors");
		arguments.push_back(plan.Request.bShaderWarningsAsErrors ? "on" : "off");
		arguments.push_back("--strip-debug");
		arguments.push_back(plan.Request.bShaderStripDebugInfo ? "on" : "off");
	}

	static Process::ChildProcessRequest MakeAssetCookerRequest(const CookOperationPlan& plan, std::string_view command, std::string_view logFileName)
	{
		Process::ChildProcessRequest process;
		process.ExecutablePath = ResolveToolExecutable(plan.Request.WorkspaceRoot, "AssetCooker", plan.ToolProfile);
		process.WorkingDirectory = plan.Request.WorkspaceRoot;
		process.LogPath = ResolveLauncherOperationLogPath(plan.Request.WorkspaceRoot, plan.Operation.Id, logFileName);

		process.Arguments = {std::string(command), "--profile", plan.ToolProfile, "--root", Strings::ToNarrow(plan.Request.WorkspaceRoot.wstring())};

		return process;
	}

	static Process::ChildProcessRequest MakeShaderCompilerCookAllRequest(const CookOperationPlan& plan)
	{
		Process::ChildProcessRequest process;
		process.ExecutablePath = ResolveToolExecutable(plan.Request.WorkspaceRoot, "ShaderCompiler", plan.ToolProfile);
		process.WorkingDirectory = Filesystem::ShowcaseDirectory(plan.Request.WorkspaceRoot);
		process.LogPath = ResolveLauncherOperationLogPath(plan.Request.WorkspaceRoot, plan.Operation.Id, "CookShaders.txt");
		process.Arguments = {"cook"};
		AppendCommonShaderCompilerArguments(plan, process.Arguments);
		return process;
	}

	static void AddStep(std::vector<CookOperationStep>& steps, CookWorkspaceScope scope, std::string displayName, Process::ChildProcessRequest request)
	{
		CookOperationStep step;
		step.Scope = scope;
		step.DisplayName = std::move(displayName);
		step.Request = std::move(request);
		steps.push_back(std::move(step));
	}

	static void AddCleanStep(std::vector<CookOperationStep>& steps, const CookOperationPlan& plan)
	{
		CookOperationStep step;
		step.DisplayName = "Clean cooked output scope";
		step.DestructivePath = plan.CookedOutputDirectory;
		steps.push_back(std::move(step));
	}

	std::vector<CookOperationStep> BuildCookProcessStepsForPlan(const CookOperationPlan& plan)
	{
		std::vector<CookOperationStep> steps;
		if (plan.Request.Mode == CookMode::Force)
		{
			AddCleanStep(steps, plan);
		}

		if (IncludesCookScope(plan, CookWorkspaceScope::Shaders))
		{
			AddStep(steps, CookWorkspaceScope::Shaders, "Cook shaders", MakeShaderCompilerCookAllRequest(plan));
		}
		if (IncludesCookScope(plan, CookWorkspaceScope::Textures))
		{
			auto request = MakeAssetCookerRequest(plan, "cook-textures", "CookTextures.txt");
			AddStep(steps, CookWorkspaceScope::Textures, "Cook textures", std::move(request));
		}
		if (IncludesCookScope(plan, CookWorkspaceScope::SceneAssets))
		{
			auto request = MakeAssetCookerRequest(plan, "cook-assets", "CookSceneAssets.txt");
			AddStep(steps, CookWorkspaceScope::SceneAssets, "Cook scene assets", std::move(request));
		}
		return steps;
	}
}
