#include "Cook/CookPlanReadiness.h"

#include "Core/Public/Paths/CookedAssetPaths.h"
#include "ToolOutputPaths.h"

#include "Cook/CookOperationProcessRequests.h"
#include "Build/Toolchains/ShaderCompilerSdkDiscovery.h"
#include "SparkleLauncher/BuildProfileCatalog.h"
#include "Workspace/LauncherProductPaths.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <system_error>
#include <unordered_set>

namespace SparkleLauncher
{
	static std::vector<std::string> FindMissingCookToolSupport(const std::filesystem::path& toolPath)
	{
		std::vector<std::string> missingEntries;
		if (toolPath.stem() != "ShaderCompiler")
		{
			return missingEntries;
		}
		const std::filesystem::path toolDirectory = toolPath.parent_path();
		std::error_code errorCode;
		const auto requireRuntimeFile = [&](std::string_view name)
		{
			errorCode.clear();
			const bool bFileAvailable = std::filesystem::is_regular_file(toolDirectory / name, errorCode) && !errorCode;
			if (!bFileAvailable)
			{
				missingEntries.emplace_back(name);
			}
		};
		requireRuntimeFile("ShaderMake.exe");
		for (std::string_view sdkFile : GetShaderCompilerRequiredSdkFiles())
		{
			constexpr std::string_view binaryPrefix = "Bin/";
			if (!sdkFile.starts_with(binaryPrefix))
			{
				continue;
			}
			requireRuntimeFile(sdkFile.substr(binaryPrefix.size()));
		}

		if (!HasShaderCompilerStandardModules(toolDirectory))
		{
			missingEntries.emplace_back("slang-standard-module-*");
		}

		return missingEntries;
	}

	static std::string ResolveCookToolProfile(std::string_view gameProfileName)
	{
		const std::optional<BuildProfile> gameProfile = FindBuildProfile(gameProfileName);
		if (!gameProfile.has_value())
		{
			return "DevelopmentEditor";
		}

		for (const BuildProfile& profile : GetBuildProfileCatalog())
		{
			if (profile.State == gameProfile->State && profile.Target == BuildProfileTarget::Editor)
			{
				return profile.Name;
			}
		}

		return "DevelopmentEditor";
	}

	static bool ValidateCookScopes(CookOperationPlan& plan)
	{
		if (plan.Kind == CookOperationKind::CookWorkspace && plan.Request.SelectedScopes.empty())
		{
			plan.ReadinessMessages.push_back("Select at least one output to cook.");
			return false;
		}
		return true;
	}

	static bool CheckCookTool(const std::filesystem::path& toolPath, std::vector<std::string>& messages)
	{
		std::error_code errorCode;
		if (!std::filesystem::is_regular_file(toolPath, errorCode))
		{
			messages.push_back("Cook tool is missing; sync products or build cooking tools: " + toolPath.string());
			return false;
		}

		const auto missingSupportEntries = FindMissingCookToolSupport(toolPath);
		if (!missingSupportEntries.empty())
		{
			messages.push_back(
			    "Cook tool runtime support bundle is incomplete beside " + toolPath.filename().string()
			    + "; sync the complete product bundle or rebuild cooking tools: " + Strings::Join(missingSupportEntries, ", "));
			return false;
		}
		return true;
	}

	static void NormalizeCookScopes(CookOperationPlan& plan)
	{
		if (plan.Kind != CookOperationKind::CookWorkspace)
		{
			return;
		}
		std::vector<CookWorkspaceScope>& scopes = plan.Request.SelectedScopes;
		for (std::size_t index = 0; index < scopes.size(); ++index)
		{
			scopes.erase(std::remove(scopes.begin() + index + 1, scopes.end(), scopes[index]), scopes.end());
		}
	}

	bool CheckCookConfirmation(CookOperationPlan& plan)
	{
		if (plan.Request.Mode != CookMode::Force || plan.Request.bForceRecookConfirmed)
		{
			return true;
		}
		plan.ReadinessMessages.push_back("Clean before cooking requires confirmation for: " + plan.CookedOutputDirectory.string());
		return false;
	}

	void PrepareCookPlanInputs(CookOperationPlan& plan)
	{
		NormalizeCookScopes(plan);
		plan.ToolProfile = ResolveCookToolProfile(plan.Request.GameProfile);
		plan.CookedOutputDirectory = Filesystem::ShowcaseCookedDirectory(SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot).ProductRoot);
	}

	bool CheckCookInputs(CookOperationPlan& plan)
	{
		const bool bScopesSupported = ValidateCookScopes(plan);
		bool bToolsAvailable = true;
		std::unordered_set<std::filesystem::path> checkedTools;
		for (const auto& step : plan.Steps)
		{
			const auto& executable = step.Request.ExecutablePath;
			if (!step.bDestructive && checkedTools.insert(executable).second)
			{
				bToolsAvailable &= CheckCookTool(executable, plan.ReadinessMessages);
			}
		}
		if (IncludesCookScope(plan, CookWorkspaceScope::Textures))
		{
			const auto textureCooker = ResolveToolExecutable(plan.Request.WorkspaceRoot, "TextureCooker", plan.ToolProfile);
			bToolsAvailable &= CheckCookTool(textureCooker, plan.ReadinessMessages);
		}
		return bScopesSupported && bToolsAvailable;
	}
}
