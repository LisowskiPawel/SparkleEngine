#include "SparkleLauncher/BuildWorkspaceOperations.h"

#include "Workspace/LauncherProductPaths.h"
#include "Build/BuildWorkspaceProcessRequests.h"
#include "Dependencies/SourceDependencySync.h"
#include "SparkleLauncher/SourceDependencyState.h"
#include "Build/CMakeBuildTree.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <utility>

namespace SparkleLauncher
{
	static bool RequireConfigurePrerequisites(BuildWorkspaceOperationPlan& plan)
	{
		if (plan.Toolchain.bConfigurePrerequisitesAvailable)
		{
			return true;
		}

		plan.ReadinessMessages.push_back("Enabled workspace configure prerequisites are incomplete.");
		for (const ToolchainItemStatus& item : plan.Toolchain.Items)
		{
			const bool bUnresolvedRequiredToolId = item.Id == "shader-compiler-sdk" || item.Id == "vulkan-sdk";
			const bool bUnresolvedRequiredToolState = bUnresolvedRequiredToolId && (item.State != ToolchainItemState::Found);
			const bool bUnresolvedRequiredTool = bUnresolvedRequiredToolState && (!item.Detail.empty());

			if (bUnresolvedRequiredTool)
			{
				plan.ReadinessMessages.push_back(item.Detail);
			}
		}
		return false;
	}

	static bool RequireSyncedSourceDependencies(BuildWorkspaceOperationPlan& plan)
	{
		auto problem = FindUnavailableSourceDependency(plan.Request.WorkspaceRoot);
		if (!problem)
		{
			return true;
		}

		plan.ReadinessMessages.push_back(std::move(*problem));
		return false;
	}

	static bool AdmitWorkspaceBuild(BuildWorkspaceOperationPlan& plan)
	{
		const auto tree = InspectCMakeBuildTree(plan.Request, plan.Toolchain);
		if (!tree.Incompatibility.empty())
		{
			SetOperationFailure(plan.Operation, OperationProblemKind::Prerequisite, tree.Incompatibility, "Run Clean with Native compilation artifacts, then generate build files.");
			return false;
		}

		if (!plan.Toolchain.bRequiredToolsAvailable)
		{
			plan.ReadinessMessages.push_back("Required host prerequisites are missing or unsupported.");
			return false;
		}

		if (plan.Kind == BuildWorkspaceOperationKind::BuildWorkspace && plan.Request.SelectedScopes.empty())
		{
			plan.ReadinessMessages.push_back("Select at least one workspace build scope.");
			return false;
		}

		const bool bConfigureOnly = plan.Kind == BuildWorkspaceOperationKind::GenerateBuildFiles;
		plan.bConfigure = bConfigureOnly || plan.Request.bForceConfigure || !tree.bGenerated;
		return RequireConfigurePrerequisites(plan) && (bConfigureOnly || RequireSyncedSourceDependencies(plan));
	}

	const std::vector<BuildWorkspaceOperationDefinition>& GetBuildWorkspaceOperationDefinitions()
	{
		static const std::vector<BuildWorkspaceOperationDefinition> definitions = {
		    {BuildWorkspaceOperationKind::SyncCode, "workspace.sync-code", "Sync Code", "Sync the enabled pinned source dependencies."},
		    {BuildWorkspaceOperationKind::GenerateBuildFiles,
		        "workspace.generate-build-files",
		        "Generate Build Files",
		        "Refresh generated CMake and IDE build files for the selected generator, platform, toolset, and Qt kit."},
		    {BuildWorkspaceOperationKind::BuildWorkspace,
		        "workspace.build",
		        "Build Workspace",
		        "Build the selected editor, game and cooking-tool scopes; refresh generated workspace files when needed."},
		    {BuildWorkspaceOperationKind::CompileEditor, "workspace.build.editor", "Build Editor", "Optional local rebuild of the editor target."},
		    {BuildWorkspaceOperationKind::CompileGame, "workspace.build.game", "Build Game", "Optional local rebuild of the game target."},
		    {BuildWorkspaceOperationKind::BuildCookTools, "cook.tools.prepare", "Build Cooking Tools", "Optional local build of tools required by recook workflows."},
		};

		return definitions;
	}

	const BuildWorkspaceOperationDefinition* FindBuildWorkspaceOperationDefinition(std::string_view operationId)
	{
		const std::vector<BuildWorkspaceOperationDefinition>& definitions = GetBuildWorkspaceOperationDefinitions();
		const auto found = std::find_if(definitions.begin(), definitions.end(), [operationId](const BuildWorkspaceOperationDefinition& definition) { return definition.Id == operationId; });
		return found == definitions.end() ? nullptr : &*found;
	}

	static void PrepareBuildSteps(BuildWorkspaceOperationPlan& plan)
	{
		try
		{
			plan.Steps = BuildProcessStepsForPlan(plan);
		}
		catch (const Diagnostics::Error& error)
		{
			plan.bCanRun = false;
			plan.Steps.clear();
			plan.ReadinessMessages.push_back(std::string("Operation planning failed: ") + error.what());
		}
	}

	BuildWorkspaceOperationPlan PlanLauncherOperation(std::string_view operationId, const BuildWorkspaceOperationRequest& request)
	{
		BuildWorkspaceOperationPlan plan;
		const BuildWorkspaceOperationDefinition* definition = FindBuildWorkspaceOperationDefinition(operationId);
		if (definition == nullptr)
		{
			plan.Operation = MakeOperationRecord(std::string(operationId), "Unknown build operation");
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Unknown build/workspace operation id.", "Choose a registered Build or Sync operation, then retry.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return plan;
		}

		plan.Kind = definition->Kind;
		plan.Operation = MakeOperationRecord(definition->Id, definition->DisplayName);
		plan.Request = request;
		if (!HasBuildSources(request.WorkspaceRoot))
		{
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Source workspace operations are unavailable in a portable package.", "Use a source checkout for this operation.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return plan;
		}

		if (plan.Kind == BuildWorkspaceOperationKind::SyncCode)
		{
			PrepareSourceDependencySync(plan);
			return plan;
		}

		plan.Toolchain = DetectBuildToolchain(request.PreferredIde, request.Compiler);
		plan.bCanRun = AdmitWorkspaceBuild(plan);
		if (plan.bCanRun)
		{
			PrepareBuildSteps(plan);
		}
		return plan;
	}
}
