#pragma once

#include "SparkleLauncher/OperationModel.h"
#include "SparkleLauncher/LauncherProcess.h"
#include "SparkleLauncher/LauncherContentDefaults.h"

#include <cstdint>
#include <filesystem>
#include <optional>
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

	enum class WorkspaceCompiler : std::uint8_t
	{
		Msvc,
		ClangCl
	};

	struct ToolchainItemStatus
	{
		std::string Id;
		std::string DisplayName;
		bool bRequired = true;
		ToolchainItemState State = ToolchainItemState::Missing;
		std::filesystem::path Path;
		std::string Detail;
		std::optional<WorkspaceCompiler> Compiler;
	};

	struct BuildToolchainStatus
	{
		std::string Generator;
		std::string Platform = "x64";
		std::string Toolset;
		std::filesystem::path CMakePath;
		std::filesystem::path MSBuildPath;
		std::filesystem::path NinjaPath;
		std::filesystem::path RiderPath;
		std::filesystem::path GitPath;
		std::filesystem::path VswherePath;
		std::filesystem::path VisualStudioPath;
		std::filesystem::path VisualStudioIdePath;
		std::filesystem::path ClangClPath;
		std::filesystem::path QtRootPath;
		std::filesystem::path QtQmakePath;
		std::filesystem::path ShaderCompilerSdkRoot;
		std::filesystem::path VulkanSdkRoot;
		std::string WindowsSdkVersion;
		std::vector<ToolchainItemStatus> Items;
		WorkspaceCompiler Compiler = WorkspaceCompiler::Msvc;
		bool bRequiredToolsAvailable = false;
		bool bConfigurePrerequisitesAvailable = true;
	};

	struct WorkspaceFeatureSettings
	{
		bool bContentPipelineEnabled = false;
		bool bShaderCompilerEnabled = false;
		bool bNvidiaStreamlineEnabled = false;
	};

	enum class WorkspaceIde : std::uint8_t
	{
		VisualStudio,
		Rider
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
		std::string ContentId = kDefaultContentId;
		std::string EditorProfile = "DevelopmentEditor";
		std::string GameProfile = "DevelopmentGame";
		WorkspaceIde PreferredIde = WorkspaceIde::VisualStudio;
		WorkspaceCompiler Compiler = WorkspaceCompiler::Msvc;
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
	std::string DisplayName(WorkspaceIde ide);
	bool TryParseWorkspaceIde(std::string_view text, WorkspaceIde& outIde);
	std::string DisplayName(WorkspaceCompiler compiler);
	std::string WorkspaceCompilerCommandLineValue(WorkspaceCompiler compiler);
	bool TryParseWorkspaceCompiler(std::string_view text, WorkspaceCompiler& outCompiler);
	WorkspaceFeatureSettings GetLauncherWorkspaceFeatureSettings();
	const std::vector<BuildWorkspaceOperationDefinition>& GetBuildWorkspaceOperationDefinitions();
	const BuildWorkspaceOperationDefinition* FindBuildWorkspaceOperationDefinition(std::string_view operationId);
	BuildToolchainStatus DetectBuildToolchain(WorkspaceIde preferredIde, WorkspaceCompiler compiler = WorkspaceCompiler::Msvc);
	BuildWorkspaceOperationPlan PlanLauncherOperation(std::string_view operationId, const BuildWorkspaceOperationRequest& request);
	OperationRecord RunLauncherOperationPlan(BuildWorkspaceOperationPlan plan, const Process::ChildProcessOutputCallback& outputCallback = {}, std::stop_token cancellation = {});
}
