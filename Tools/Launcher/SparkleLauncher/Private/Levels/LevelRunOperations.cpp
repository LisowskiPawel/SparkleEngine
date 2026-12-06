#include "SparkleLauncher/LevelRunOperations.h"

#include "Core/Public/Strings/StringUtils.h"
#include "ToolOutputPaths.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "Cook/CookedContentReadiness.h"
#include "Levels/CookedLevelReadiness.h"
#include "Levels/LevelRunOperationProcessRequests.h"
#include "ExternalCapture/ExternalCaptureDiscovery.h"
#include "GpuCrash/GpuCrashLaunch.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <optional>
#include <system_error>

namespace SparkleLauncher
{
	static std::optional<std::filesystem::path> ResolveRequestedLevel(LevelRunOperationPlan& plan)
	{
		if (plan.Request.LevelId == "Empty")
		{
			return std::filesystem::path{};
		}
		const auto levelId = std::filesystem::path(Strings::ToWide(plan.Request.LevelId));
		const auto levels = plan.Step.Request.WorkingDirectory / "Levels";
		auto document = levels / levelId;
		document += ".level";
		std::error_code error;
		const bool bSimpleLevelId = !levelId.has_root_path() && !levelId.has_parent_path();
		const bool bDocumentPresent = Paths::IsUnderRoot(document, levels) && std::filesystem::is_regular_file(document, error);
		if (!bSimpleLevelId || !bDocumentPresent)
		{
			plan.ReadinessMessages.push_back("Requested Showcase level definition was not found: " + plan.Request.LevelId);
			return std::nullopt;
		}
		return document;
	}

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
		if (plan.Request.GpuCrashMode == RhiGpuCrashMode::Aftermath)
		{
			plan.TargetName += "GpuCrashReceipt";
		}

		return true;
	}

	static bool InspectRunReadiness(LevelRunOperationPlan& plan, const std::filesystem::path& cookedRoot, const std::filesystem::path& levelDocument)
	{
		std::error_code errorCode;
		const bool bExecutableReady = std::filesystem::is_regular_file(plan.Step.Request.ExecutablePath, errorCode);
		errorCode.clear();
		const bool bContentDirectoryReady = std::filesystem::is_directory(plan.Step.Request.WorkingDirectory, errorCode);

		const auto cooked = InspectCookedContentReadiness(cookedRoot, plan.Request.GraphicsApi);
		const bool bLevelSceneReady = HasPreparedLevelScene(cookedRoot, levelDocument);

		if (!bExecutableReady)
		{
			plan.ReadinessMessages.push_back("Selected product executable is missing; compile " + plan.TargetName + " first.");
		}
		if (!bContentDirectoryReady)
		{
			plan.ReadinessMessages.push_back("Content working directory is missing or invalid: " + Strings::ToNarrow(plan.Step.Request.WorkingDirectory.wstring()));
		}
		if (!bLevelSceneReady)
		{
			plan.ReadinessMessages.push_back("The selected level's cooked scene or mesh outputs are missing or incomplete. Cook Scenes and Meshes, then retry.");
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

		const bool bProductReady = bExecutableReady && bContentDirectoryReady;
		const bool bContentReady = bLevelSceneReady && cooked.IsReady();
		return bProductReady && bContentReady;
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

		if (!PrepareGpuCrashLaunch(plan))
		{
			return plan;
		}

		const auto capture = InspectExternalCaptureProvider(plan.Request.CaptureProvider, plan.Request.GraphicsApi, plan.Request.ProductProfile);
		if (!capture.Available())
		{
			plan.ReadinessMessages.push_back(capture.Detail);
			return plan;
		}

		const auto outputs = plan.Request.GpuCrashMode == RhiGpuCrashMode::Off ? SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot)
		                                                                       : SparkleTools::ResolveToolOutputPaths(plan.Request.WorkspaceRoot, "gpu-crash");
		if (!ResolveRunProduct(plan, outputs))
		{
			return plan;
		}
		const auto levelDocument = ResolveRequestedLevel(plan);
		if (!levelDocument)
		{
			return plan;
		}

		plan.Step.Request.Environment.push_back({"SPARKLE_STARTUP_LEVEL", plan.Request.LevelId});

		const auto cookedRoot = Filesystem::ShowcaseCookedDirectory(outputs.ProductRoot);
		plan.bCanRun = InspectRunReadiness(plan, cookedRoot, *levelDocument);

		if (plan.bCanRun)
		{
			ConfigureLevelRunStep(plan);
		}

		return plan;
	}
}
