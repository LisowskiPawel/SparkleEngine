#include "SparkleLauncher/LevelRunOperations.h"

#include "Core/Public/Diagnostics/Error.h"
#include "ProjectLevelCatalog.h"
#include "ToolOutputPaths.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Cook/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/LevelRunOperationProcessRequests.h"
#include "ExternalCapture/ExternalCaptureDiscovery.h"
#include "Core/Public/Paths/FileSystemPaths.h"

#include <algorithm>
#include <optional>
#include <system_error>

namespace SparkleLauncher
{
	static bool ResolveRunProduct(LevelRunOperationPlan& plan, const SparkleTools::ToolOutputPaths& outputs)
	{
		const BuildProfileTarget expectedTarget = plan.Request.RunMode == LevelRunMode::Editor ? BuildProfileTarget::Editor : BuildProfileTarget::Game;
		const std::optional<BuildProfile> profile = FindBuildProfile(plan.Request.ProductProfile);
		if (!profile.has_value() || profile->Target != expectedTarget)
		{
			plan.ReadinessMessages.push_back("Profile does not match the selected " + std::string(ToString(plan.Request.RunMode)) + " run mode: " + plan.Request.ProductProfile);
			return false;
		}

		const std::string target = ShowcaseTargetName(*profile);
		const auto role = plan.Request.RunMode == LevelRunMode::Editor ? "editor" : "game";
		const auto product = outputs.ShowcaseTargetOutputs(role, profile->Name);
		plan.Step.Request.ExecutablePath = product.BinaryDirectory / (target + ".exe");
		plan.Step.Request.WorkingDirectory = Filesystem::ShowcaseDirectory(plan.Request.WorkspaceRoot);

		plan.TargetName = target;

		return true;
	}

	static bool InspectRunReadiness(LevelRunOperationPlan& plan, const std::filesystem::path& cookedRoot, const ProjectLevelCatalogEntry& level)
	{
		std::error_code errorCode;
		const bool bExecutableReady = std::filesystem::is_regular_file(plan.Step.Request.ExecutablePath, errorCode);

		const auto cooked = InspectCookedContentReadiness(cookedRoot, plan.Request.GraphicsApi);
		const bool bLevelSceneReady = HasPreparedLevelScene(cookedRoot, level);

		if (!bExecutableReady)
		{
			plan.ReadinessMessages.push_back("Selected product executable is missing; compile " + plan.TargetName + " first.");
		}
		if (!bLevelSceneReady)
		{
			plan.ReadinessMessages.push_back("The selected level definition or its cooked scene and meshes are missing or invalid. Check the level and cook Scenes and Meshes.");
		}
		if (!cooked.bTexturesReady)
		{
			plan.ReadinessMessages.push_back("The default cooked textures are missing or incomplete. Cook Textures, then retry.");
		}
		switch (cooked.Shaders)
		{
			case CookedShaderPublicationState::Ready:
				break;
			case CookedShaderPublicationState::Invalid:
				plan.ReadinessMessages.push_back("Cooked shaders are incomplete or incompatible with " + plan.Request.GraphicsApi + ". Cook Shaders, then retry.");
				break;
			case CookedShaderPublicationState::Missing:
				plan.ReadinessMessages.push_back("The complete cooked shader generation is missing.");
				break;
		}

		return bExecutableReady && bLevelSceneReady && cooked.IsReady();
	}

	std::string_view ToString(LevelRunMode mode) noexcept
	{
		switch (mode)
		{
			case LevelRunMode::Editor:
				return "editor";
			case LevelRunMode::Game:
				return "game";
		}

		return "unknown";
	}

	const std::vector<LevelRunOperationDefinition>& GetLevelRunOperationDefinitions()
	{
		static const std::vector<LevelRunOperationDefinition> definitions = {
		    {"levels.run", "Run Level", "Open a Showcase level in Editor or Game."},
		};

		return definitions;
	}

	const LevelRunOperationDefinition* FindLevelRunOperationDefinition(std::string_view operationId)
	{
		const std::vector<LevelRunOperationDefinition>& definitions = GetLevelRunOperationDefinitions();
		const auto found = std::find_if(definitions.begin(), definitions.end(), [operationId](const LevelRunOperationDefinition& definition) { return definition.Id == operationId; });
		return found == definitions.end() ? nullptr : &*found;
	}

	LevelRunOperationPlan PlanLauncherOperation(std::string_view operationId, const LevelRunOperationRequest& request)
	{
		LevelRunOperationPlan plan;
		const LevelRunOperationDefinition* definition = FindLevelRunOperationDefinition(operationId);
		if (definition == nullptr)
		{
			plan.Operation = MakeOperationRecord(std::string(operationId), "Unknown level run operation");
			SetOperationFailure(plan.Operation, OperationProblemKind::Planning, "Unknown level run operation id.", "Choose the registered Run Level operation, then retry.");
			plan.ReadinessMessages.push_back(plan.Operation.Failure->Summary);
			return plan;
		}

		plan.Request = request;
		plan.Operation = MakeOperationRecord(definition->Id, definition->DisplayName);

		if (plan.Request.LevelId.empty())
		{
			plan.ReadinessMessages.push_back("A Showcase level ID is required.");
			return plan;
		}
		if (plan.Request.GraphicsApi != "d3d12" && plan.Request.GraphicsApi != "vulkan")
		{
			plan.ReadinessMessages.push_back("Unknown graphics API: " + plan.Request.GraphicsApi);
			return plan;
		}

		const auto capture = InspectExternalCaptureProvider(plan.Request.CaptureProvider, plan.Request.GraphicsApi, plan.Request.ProductProfile);
		if (!capture.Available())
		{
			plan.ReadinessMessages.push_back(capture.Detail);
			return plan;
		}

		const auto outputs = plan.Request.bEnableGpuCrashDebugging ? SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot, "gpu-crash")
		                                                           : SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot);
		if (!ResolveRunProduct(plan, outputs))
		{
			return plan;
		}
		try
		{
			const auto catalog = LoadProjectLevelCatalog(plan.Step.Request.WorkingDirectory);
			const auto level = std::ranges::find(catalog.levels, plan.Request.LevelId, &ProjectLevelCatalogEntry::id);
			if (level == catalog.levels.end())
			{
				throw Diagnostics::Error("Requested level '" + plan.Request.LevelId + "' is not present in Levels.catalog.");
			}
			const auto cookedRoot = Filesystem::ShowcaseCookedDirectory(outputs.ProductRoot);
			plan.bCanRun = InspectRunReadiness(plan, cookedRoot, *level);
		}
		catch (const Diagnostics::Error& error)
		{
			plan.ReadinessMessages.push_back(error.what());
		}

		if (plan.bCanRun)
		{
			ConfigureLevelRunStep(plan);
		}

		return plan;
	}
}
