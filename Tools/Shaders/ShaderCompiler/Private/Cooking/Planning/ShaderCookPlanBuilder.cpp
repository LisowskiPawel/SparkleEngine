#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "ToolOutputPaths.h"

#include "Cooking/Planning/ShaderCookPlanBuilder.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Contracts/ShaderContractCatalogBuilder.h"
#include "Contracts/ShaderContractValidator.h"
#include "Cooking/Planning/ShaderCompileJobBuilder.h"
#include "Cooking/Planning/ShaderCookPlanner.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <span>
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

static void BuildCompileJobs(const ShaderCookSettings& settings, std::span<const std::size_t> selectedShaders, ShaderCookPipelinePlan& plan)
{
	if (selectedShaders.empty())
	{
		return;
	}
	const ShaderCompileJobBuilder jobBuilder(plan.catalog);
	const std::uint64_t compilerVersion = ReadShaderCompilerToolchain().Version;
	plan.jobs.reserve(selectedShaders.size() * settings.targets.size());
	for (const std::size_t shaderIndex : selectedShaders)
	{
		const ShaderContract& shader = plan.catalog[shaderIndex];
		const std::size_t firstJob = plan.jobs.size();
		ShaderDependencyRecord record{.ShaderTypeName = shader.shaderName};
		for (const ShaderTarget target : settings.targets)
		{
			ShaderCompileJob job = jobBuilder.Build(settings, shader, target, compilerVersion, plan.sources);
			job.ShaderIndex = shaderIndex;
			auto& paths = record.VirtualDependencies;
			paths.insert(paths.end(), job.VirtualDependencies.begin(), job.VirtualDependencies.end());
			plan.jobs.push_back(std::move(job));
		}
		record.VirtualSourcePath = plan.jobs[firstJob].Request.VirtualSourcePath;
		plan.dependencyManifest.Replace(shader.shaderTypeId, std::move(record));
	}
}

ShaderCookPipelinePlan BuildShaderCookPlan(const ShaderCookSettings& settings)
{
	ValidateTargets(settings.targets);
	ShaderCookPipelinePlan plan;
	plan.dependencyManifest = ReadDependencyManifest(settings);
	plan.catalog = BuildShaderContractCatalog();
	ValidateShaderContracts(plan.catalog);

	const auto selectedShaders = SelectShadersForCook(settings, plan.dependencyManifest, plan.catalog);
	plan.bSelectedFullCatalog = selectedShaders.size() == plan.catalog.size();
	BuildCompileJobs(settings, selectedShaders, plan);
	plan.removedShaderTypeCount = plan.dependencyManifest.ReconcileCatalog(plan.catalog);
	return plan;
}
