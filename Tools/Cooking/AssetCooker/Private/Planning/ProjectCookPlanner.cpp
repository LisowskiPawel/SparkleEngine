#include "ProjectCookPlanner.h"
#include "ToolOutputPaths.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Level/LevelDocumentReader.h"
#include "ProjectLevelCatalog.h"
#include "SourceSceneImporter.h"

#include <format>
#include <map>
#include <optional>
#include <system_error>
#include <unordered_set>
#include <utility>

std::optional<std::string_view> ProjectCookPlanner::ResolveToolProfile(std::string_view configuration) noexcept
{
	if (configuration == "DebugEditor" || configuration == "DebugGame")
	{
		return "DebugEditor";
	}
	if (configuration == "DevelopmentEditor" || configuration == "DevelopmentGame")
	{
		return "DevelopmentEditor";
	}
	if (configuration == "ShippingEditor" || configuration == "ShippingGame")
	{
		return "ShippingEditor";
	}
	return std::nullopt;
}

bool ProjectCookPlanner::BuildProjectCookPlan(
    const std::filesystem::path& workspaceRoot,
    const std::filesystem::path& projectRoot,
    std::string_view toolProfile,
    AssetCookerCategory category,
    AssetCookerProjectCookPlan& outPlan,
    AssetCookerDiagnostics& diagnostics)
{
	outPlan = {};
	const auto outputs = SparkleTools::ResolveToolOutputPaths(workspaceRoot);
	outPlan.projectRoot = projectRoot;
	outPlan.shaderCompilerPath = outputs.ToolTargetOutputs("ShaderCompiler", toolProfile).BinaryDirectory / "ShaderCompiler.exe";
	outPlan.textureCookerPath = outputs.ToolTargetOutputs("TextureCooker", toolProfile).BinaryDirectory / "TextureCooker.exe";
	outPlan.temporaryRoot = outputs.ToolScratchDirectory("AssetCooker", toolProfile);
	AddPlanSteps(category, outPlan.steps);

	if (!CategoryNeedsScenes(category))
	{
		return true;
	}

	return CollectSceneProducts(outPlan, diagnostics);
}

bool ProjectCookPlanner::CategoryNeedsScenes(AssetCookerCategory category) noexcept
{
	return category == AssetCookerCategory::All || category == AssetCookerCategory::Textures || category == AssetCookerCategory::SceneAssets;
}

static std::size_t AdmitSceneSource(
    const std::filesystem::path& meshRoot,
    const std::filesystem::path& sourcePath,
    std::map<std::string, std::size_t>& sourceIndices,
    std::vector<AssetCookerSceneEntry>& entries)
{
	const auto relativePath = Paths::TryMakeRelativeUnderRoot(sourcePath, meshRoot);
	if (!relativePath)
	{
		throw Diagnostics::Error(std::format("Scene source must remain under Assets/Meshes: '{}'.", sourcePath.string()));
	}
	if (!SupportsSourceScenePath(sourcePath))
	{
		throw Diagnostics::Error(std::format("Unsupported scene source extension: '{}'.", sourcePath.string()));
	}
	std::error_code error;
	if (!std::filesystem::is_regular_file(sourcePath, error))
	{
		throw Diagnostics::Error(std::format("Exact scene source is missing or unreadable: '{}'.", sourcePath.string()));
	}
	std::filesystem::path sceneIdPath = *relativePath;
	const std::string sceneId = sceneIdPath.replace_extension().generic_string();
	const auto [entry, bInserted] = sourceIndices.try_emplace(sceneId, entries.size());
	if (bInserted)
	{
		entries.push_back({sceneId, sourcePath});
	}
	else if (entries[entry->second].sourcePath != sourcePath)
	{
		throw Diagnostics::Error(std::format("Scene sources share cooked identity '{}'.", sceneId));
	}
	return entry->second;
}

static std::filesystem::path ReadLevelSceneAsset(const ProjectLevelCatalogEntry& level)
{
	LevelDesc description = LevelParsing::ReadLevelDescription(level.sourcePath);
	if (description.sceneAsset.empty() != level.sceneSourcePaths.empty())
	{
		throw Diagnostics::Error(std::format("Level '{}' must declare both a scene asset and scene inputs, or omit both.", level.id));
	}
	return std::move(description.sceneAsset);
}

bool ProjectCookPlanner::CollectSceneProducts(AssetCookerProjectCookPlan& plan, AssetCookerDiagnostics& diagnostics)
{
	const auto meshRoot = Paths::Normalize(plan.projectRoot / "Assets" / "Meshes");
	std::map<std::string, std::size_t> sourceIndices;
	std::unordered_set<std::wstring> sceneAssets;
	try
	{
		const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(plan.projectRoot);
		for (const ProjectLevelCatalogEntry& level : catalog.levels)
		{
			if (!level.bSelected)
			{
				continue;
			}
			auto sceneAsset = ReadLevelSceneAsset(level);
			if (!sceneAsset.empty())
			{
				if (!sceneAssets.insert(Paths::MakePathKey(sceneAsset)).second)
				{
					throw Diagnostics::Error(std::format("Level '{}' repeats a selected scene asset.", level.id));
				}
				auto& product = plan.sceneProducts.emplace_back();
				product.sceneAsset = std::move(sceneAsset);
				for (const auto& source : level.sceneSourcePaths)
				{
					product.sourceIndices.push_back(AdmitSceneSource(meshRoot, source, sourceIndices, plan.sceneEntries));
				}
			}
			if (!catalog.HasLevelSourceInputs(level))
			{
				throw Diagnostics::Error(std::format("Catalog level '{}' is unavailable: '{}'.", level.id, level.sourcePath.string()));
			}
		}
	}
	catch (const Diagnostics::Error& error)
	{
		diagnostics.AddError(error.what());
		return false;
	}
	return true;
}

void ProjectCookPlanner::AddPlanSteps(AssetCookerCategory category, std::vector<AssetCookerPlanStep>& outSteps)
{
	switch (category)
	{
		case AssetCookerCategory::All:
			outSteps = {AssetCookerPlanStep::Shaders, AssetCookerPlanStep::Textures, AssetCookerPlanStep::SceneAssets};
			break;
		case AssetCookerCategory::Shaders:
			outSteps.push_back(AssetCookerPlanStep::Shaders);
			break;
		case AssetCookerCategory::Textures:
			outSteps.push_back(AssetCookerPlanStep::Textures);
			break;
		default:
			outSteps.push_back(AssetCookerPlanStep::SceneAssets);
			break;
	}
}
