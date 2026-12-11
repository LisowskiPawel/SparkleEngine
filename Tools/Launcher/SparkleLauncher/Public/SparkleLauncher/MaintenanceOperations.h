#pragma once

#include "SparkleLauncher/OperationModel.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace SparkleLauncher
{
	enum class BuildWorkspaceScope : std::uint8_t;
	enum class CookWorkspaceScope : std::uint8_t;

	enum class CleanScope : std::uint8_t
	{
		All,
		Content,
		NativeCompilation,
		ThirdPartyCompilation
	};

	struct CleanScopeOption
	{
		CleanScope Scope;
		std::string_view Id;
		std::string_view Label;
	};

	struct MaintenanceOperationDefinition
	{
		std::string Id;
		std::string DisplayName;
		std::string Description;
	};

	struct MaintenanceCleanStep
	{
		std::string DisplayName;
		std::filesystem::path DestructivePath;
		std::string PreviewDetail;
		std::vector<std::filesystem::path> PreservedPaths;
	};

	std::vector<MaintenanceCleanStep> BuildLevelCleanPaths(const std::filesystem::path& contentRoot);

	struct ActionCleanTargetRequest
	{
		std::filesystem::path WorkspaceRoot;
		std::string OperationId;
		std::string EditorProfile;
		std::string GameProfile;
		std::vector<BuildWorkspaceScope> BuildScopes;
		std::vector<CookWorkspaceScope> CookScopes;
	};

	bool SupportsActionSpecificClean(std::string_view operationId);
	std::vector<MaintenanceCleanStep> BuildActionCleanPaths(const ActionCleanTargetRequest& request);

	struct MaintenanceOperationRequest
	{
		std::filesystem::path WorkspaceRoot;
		std::string EditorProfile = "DevelopmentEditor";
		std::vector<CleanScope> RequestedCleanScopes{CleanScope::Content};
		std::vector<MaintenanceCleanStep> RequestedCleanTargets;
		bool bCleanLevelContent = false;
		bool bDestructiveActionConfirmed = false;
	};

	struct MaintenanceOperationPlan
	{
		OperationRecord Operation;
		std::filesystem::path WorkspaceRoot;
		bool bClearLevelSelection = false;
		std::vector<MaintenanceCleanStep> Steps;
		std::vector<std::string> ReadinessMessages;
		bool bCanRun = false;
	};

	std::span<const CleanScopeOption> CleanScopeOptions() noexcept;
	bool TryParseCleanScope(std::string_view text, CleanScope& outScope) noexcept;
	const std::vector<MaintenanceOperationDefinition>& GetMaintenanceOperationDefinitions();
	const MaintenanceOperationDefinition* FindMaintenanceOperationDefinition(std::string_view operationId);
	MaintenanceOperationPlan PlanLauncherOperation(std::string_view operationId, const MaintenanceOperationRequest& request);
	OperationRecord RunLauncherOperationPlan(MaintenanceOperationPlan plan, const Process::ChildProcessOutputCallback& outputCallback = {}, std::stop_token cancellation = {});
}
