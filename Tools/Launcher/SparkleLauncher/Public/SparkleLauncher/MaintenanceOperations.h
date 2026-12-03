#pragma once

#include "SparkleLauncher/LauncherContentDefaults.h"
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

	struct MaintenanceCleanPathSpec
	{
		std::string DisplayName;
		std::filesystem::path Path;
		std::string Detail;
	};

	std::vector<MaintenanceCleanPathSpec> BuildLevelCleanPaths(const std::filesystem::path& contentRoot, std::string_view levelId);

	struct ActionCleanTargetRequest
	{
		std::filesystem::path WorkspaceRoot;
		std::string OperationId;
		std::string ContentId;
		std::string EditorProfile;
		std::string GameProfile;
		std::vector<BuildWorkspaceScope> BuildScopes;
		std::vector<CookWorkspaceScope> CookScopes;
	};

	bool SupportsActionSpecificClean(std::string_view operationId);
	std::vector<MaintenanceCleanPathSpec> BuildActionCleanPaths(const ActionCleanTargetRequest& request);

	struct MaintenanceOperationRequest
	{
		std::filesystem::path WorkspaceRoot;
		std::string ContentId = kDefaultContentId;
		std::string EditorProfile = "DevelopmentEditor";
		std::vector<CleanScope> RequestedCleanScopes{CleanScope::Content};
		std::vector<MaintenanceCleanPathSpec> RequestedCleanTargets;
		bool bCleanLevelContent = false;
		bool bDestructiveActionConfirmed = false;
	};

	struct MaintenanceCleanStep
	{
		std::string DisplayName;
		std::filesystem::path DestructivePath;
		std::string PreviewDetail;
		std::vector<std::filesystem::path> PreservedPaths;
	};

	struct MaintenanceOperationPlan
	{
		OperationRecord Operation;
		MaintenanceOperationRequest Request;
		std::vector<MaintenanceCleanStep> Steps;
		std::vector<std::string> ReadinessMessages;
		bool bCanRun = false;
	};

	std::span<const CleanScopeOption> CleanScopeOptions() noexcept;
	bool CleanScopeRequiresContent(CleanScope scope) noexcept;
	bool TryParseCleanScope(std::string_view text, CleanScope& outScope) noexcept;
	const std::vector<MaintenanceOperationDefinition>& GetMaintenanceOperationDefinitions();
	const MaintenanceOperationDefinition* FindMaintenanceOperationDefinition(std::string_view operationId);
	MaintenanceOperationPlan PlanLauncherOperation(std::string_view operationId, const MaintenanceOperationRequest& request);
	OperationRecord RunLauncherOperationPlan(MaintenanceOperationPlan plan, const Process::ChildProcessOutputCallback& outputCallback = {}, std::stop_token cancellation = {});
}
