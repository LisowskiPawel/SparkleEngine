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
#include <format>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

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
		for (const ShaderTarget target : settings.targets)
		{
			ShaderCompileJob job = jobBuilder.Build(settings, shader, target, compilerVersion, plan.sources);
			job.ShaderIndex = shaderIndex;
			plan.jobs.push_back(std::move(job));
		}
	}
}

static void BuildDependencyManifest(ShaderCookPipelinePlan& plan)
{
	std::unordered_map<ShaderTypeId, ShaderDependencyRecord> records;
	for (const ShaderCompileJob& job : plan.jobs)
	{
		auto [record, bInserted] = records.try_emplace(
		    job.Request.ShaderType,
		    ShaderDependencyRecord{.ShaderType = job.Request.ShaderType, .ShaderTypeName = job.Request.ShaderTypeName, .VirtualSourcePath = job.Request.VirtualSourcePath});

		const bool bMatchingRecord = record->second.ShaderTypeName == job.Request.ShaderTypeName && record->second.VirtualSourcePath == job.Request.VirtualSourcePath;
		if (!bInserted && !bMatchingRecord)
		{
			throw Diagnostics::Error(std::format("Shader type '{}' produced conflicting dependency identities.", job.Request.ShaderTypeName));
		}
		record->second.VirtualDependencies.insert(record->second.VirtualDependencies.end(), job.VirtualDependencies.begin(), job.VirtualDependencies.end());
	}
	for (auto& [shaderType, record] : records)
	{
		(void) shaderType;
		plan.dependencyManifest.Replace(std::move(record));
	}
	plan.removedShaderTypeCount = plan.dependencyManifest.RemoveUnregisteredShaderTypes(plan.registeredShaderTypes);
	plan.dependencyManifest.SortAndValidate();
	if (!plan.dependencyManifest.MatchesShaderTypes(plan.registeredShaderTypes))
	{
		throw Diagnostics::Error("Shader dependency metadata does not cover the current registered catalog. Run ShaderCompiler cook to rebuild all shaders.");
	}
}

ShaderCookPipelinePlan BuildShaderCookPlan(const ShaderCookSettings& settings)
{
	ValidateTargets(settings.targets);
	ShaderCookPipelinePlan plan;
	plan.dependencyManifest = ReadDependencyManifest(settings);
	plan.catalog = BuildShaderContractCatalog();
	ValidateShaderContracts(plan.catalog);
	plan.registeredShaderTypes.reserve(plan.catalog.size());
	for (const ShaderContract& shader : plan.catalog)
	{
		plan.registeredShaderTypes.push_back(shader.shaderTypeId);
	}

	const auto selectedShaders = SelectShadersForCook(settings, plan.dependencyManifest, plan.catalog);
	plan.bSelectedFullCatalog = selectedShaders.size() == plan.catalog.size();
	BuildCompileJobs(settings, selectedShaders, plan);
	BuildDependencyManifest(plan);
	return plan;
}
