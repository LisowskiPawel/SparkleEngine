#pragma once

#include "SparkleLauncher/OperationModel.h"
#include "SparkleLauncher/LauncherProcess.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace SparkleLauncher
{
	enum class ToolchainItemState : std::uint8_t
	{
		Found,
		Missing,
		Warning
	};

	struct ToolchainItemStatus
	{
		std::string Id;
		std::string DisplayName;
		bool bRequired = true;
		ToolchainItemState State = ToolchainItemState::Missing;
		std::filesystem::path Path;
		std::string Detail;
	};

	struct BuildToolchainStatus
	{
		std::filesystem::path CMakePath;
		std::filesystem::path NinjaPath;
		std::filesystem::path GitPath;
		std::filesystem::path ClangClPath;
		std::filesystem::path LldLinkPath;
		std::filesystem::path ResourceCompilerPath;
		std::filesystem::path AssemblerPath;
		std::filesystem::path QtRootPath;
		std::filesystem::path ShaderCompilerSdkRoot;
		std::filesystem::path VulkanSdkRoot;
		std::vector<ToolchainItemStatus> Items;
		bool bRequiredToolsAvailable = false;
		bool bConfigurePrerequisitesAvailable = true;
	};

	enum class BuildWorkspaceOperationKind : std::uint8_t
	{
		SyncCode,
		GenerateBuildFiles,
		BuildWorkspace,
		CompileEditor,
		CompileGame,
		BuildCookTools
	};

	enum class BuildWorkspaceScope : std::uint8_t
	{
		Editor,
		Game,
		CookTools
	};

	struct BuildWorkspaceOperationDefinition
	{
		BuildWorkspaceOperationKind Kind = BuildWorkspaceOperationKind::SyncCode;
		std::string Id;
		std::string DisplayName;
		std::string Description;
	};

	struct BuildWorkspaceOperationRequest
	{
		std::filesystem::path WorkspaceRoot;
		std::string EditorProfile = "DevelopmentEditor";
		std::string GameProfile = "DevelopmentGame";
		std::vector<BuildWorkspaceScope> SelectedScopes = {BuildWorkspaceScope::Editor, BuildWorkspaceScope::Game, BuildWorkspaceScope::CookTools};
		bool bForceConfigure = false;
		std::string SourceDependencyId;
	};

	struct BuildWorkspaceOperationStep
	{
		std::string Id;
		std::string DisplayName;
		Process::ChildProcessRequest Request;
	};

	struct BuildWorkspaceOperationPlan
	{
		OperationRecord Operation;
		BuildWorkspaceOperationRequest Request;
		BuildWorkspaceOperationKind Kind = BuildWorkspaceOperationKind::SyncCode;
		BuildToolchainStatus Toolchain;
		bool bConfigure = false;
		std::vector<BuildWorkspaceOperationStep> Steps;
		std::vector<std::string> ReadinessMessages;
		bool bCanRun = false;
	};

	bool HasSelectedBuildScope(const BuildWorkspaceOperationRequest& request, BuildWorkspaceScope scope);
	std::vector<std::string> ResolveWorkspaceBuildTargets(const BuildWorkspaceOperationPlan& plan, BuildWorkspaceScope scope);
	bool TryParseBuildWorkspaceScope(std::string_view text, BuildWorkspaceScope& outScope);
	const std::vector<BuildWorkspaceOperationDefinition>& GetBuildWorkspaceOperationDefinitions();
	const BuildWorkspaceOperationDefinition* FindBuildWorkspaceOperationDefinition(std::string_view operationId);
	BuildToolchainStatus DetectBuildToolchain();
	BuildWorkspaceOperationPlan PlanLauncherOperation(std::string_view operationId, const BuildWorkspaceOperationRequest& request);
	OperationRecord RunLauncherOperationPlan(BuildWorkspaceOperationPlan plan, const Process::ChildProcessOutputCallback& outputCallback = {}, std::stop_token cancellation = {});
}
