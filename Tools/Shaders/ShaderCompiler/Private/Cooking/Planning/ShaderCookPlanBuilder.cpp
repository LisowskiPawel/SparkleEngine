#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "ToolOutputPaths.h"

#include "Cooking/Planning/ShaderCookPlanBuilder.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourceMountTable.h"
#include "Contracts/ShaderContractCatalogBuilder.h"
#include "Contracts/ShaderContractValidator.h"
#include "Cooking/Planning/ShaderCompileJobBuilder.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <ranges>
#include <span>
#include <unordered_set>
#include <utility>

static void ValidateTargets(std::span<const ShaderTarget> targets)
{
	if (targets.empty())
	{
		throw Diagnostics::Error("Shader cooking requires at least one target.");
	}
	for (std::size_t targetIndex = 0; targetIndex < targets.size(); ++targetIndex)
	{
		const bool bInvalidOrDuplicateTarget = !IsShaderTarget(targets[targetIndex])
			|| std::find(targets.begin(), targets.begin() + targetIndex, targets[targetIndex]) != targets.begin() + targetIndex;

		if (bInvalidOrDuplicateTarget)
		{
			throw Diagnostics::Error("Shader cooking received an invalid or duplicate target.");
		}
	}
}

static ShaderDependencyManifest ReadDependencyManifest(const ShaderCookSettings& settings)
{
	const auto dependencyPath = SparkleTools::ShaderDependencyManifestPath(Filesystem::GetCookedShaderRootPath());
	if (!settings.changedVirtualPaths.empty())
	{
		return ShaderDependencyManifest::Read(dependencyPath);
	}
	if (!settings.shaderId.empty())
	{
		if (std::optional<ShaderDependencyManifest> existing = ShaderDependencyManifest::ReadForUpdate(dependencyPath))
		{
			return std::move(*existing);
		}
	}
	return {};
}

static std::unordered_set<ShaderTypeId> FindAffectedShaders(const ShaderCookSettings& settings, const ShaderDependencyManifest& dependencies)
{
	const auto& mounts = ShaderSourceMountTable::WorkspaceMounts();
	std::vector<std::string> paths;
	for (const auto& path : settings.changedVirtualPaths)
	{
		paths.push_back(mounts.CanonicalizeVirtualPath(path));
	}
	return dependencies.SelectAffectedShaderTypes(paths);
}

static void BuildCompileJobs(const ShaderCookSettings& settings, ShaderCookPipelinePlan& plan)
{
	const bool bNamedSelection = !settings.shaderId.empty();
	const bool bChangedSelection = !settings.changedVirtualPaths.empty();
	if (bNamedSelection && bChangedSelection)
	{
		throw Diagnostics::Error("Use one shader cook selection: shader id or changed virtual paths.");
	}

	const auto affected = bChangedSelection ? FindAffectedShaders(settings, plan.dependencyManifest) : std::unordered_set<ShaderTypeId>{};
	const auto selected = [&](std::size_t index)
	{
		const auto& shader = plan.catalog[index];
		const bool bNameMatches = !bNamedSelection || shader.Registration.ShaderName == settings.shaderId;
		const bool bChangeMatches = !bChangedSelection || affected.contains(shader.Registration.TypeId);
		return bNameMatches && bChangeMatches;
	};
	auto selectedShaders = std::views::iota(std::size_t{0}, plan.catalog.size()) | std::views::filter(selected);
	const auto selectedCount = static_cast<std::size_t>(std::ranges::distance(selectedShaders));
	plan.bSelectedFullCatalog = selectedCount == plan.catalog.size();
	if (selectedCount == 0)
	{
		if (bNamedSelection)
		{
			throw Diagnostics::Error(std::format("Unknown registered shader '{}'.", settings.shaderId));
		}
		return;
	}
	const ShaderCompileJobBuilder jobBuilder(plan.catalog);
	const std::uint64_t compilerVersion = ReadShaderCompilerToolchain().Version;
	plan.jobs.reserve(selectedCount * settings.targets.size());
	plan.bindingRemaps.reserve(selectedCount);
	for (const std::size_t shaderIndex : selectedShaders)
	{
		const ShaderContract& shader = plan.catalog[shaderIndex];
		auto record = jobBuilder.AppendJobs(settings, shader, compilerVersion, plan);
		plan.dependencyManifest.Replace(shader.Registration.TypeId, std::move(record));
	}
}

ShaderCookPipelinePlan BuildShaderCookPlan(const ShaderCookSettings& settings)
{
	ValidateTargets(settings.targets);
	ShaderCookPipelinePlan plan;
	plan.dependencyManifest = ReadDependencyManifest(settings);
	plan.catalog = BuildShaderContractCatalog();
	ValidateShaderContracts(plan.catalog);

	BuildCompileJobs(settings, plan);
	plan.removedShaderTypeCount = plan.dependencyManifest.ReconcileCatalog(plan.catalog);
	return plan;
}
