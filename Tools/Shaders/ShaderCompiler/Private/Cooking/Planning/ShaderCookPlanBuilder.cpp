#include "PCH.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "ToolOutputPaths.h"

#include "Cooking/Planning/ShaderCookPlanBuilder.h"

#include "Backend/ShaderBackends.h"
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
#include <string_view>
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
		return ShaderDependencyManifest::ReadRequired(dependencyPath);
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

static void SelectShaders(const ShaderCookSettings& settings, const ShaderContractCatalog& catalog, ShaderCookPipelinePlan& plan)
{
	plan.registeredShaderTypes.reserve(catalog.size());
	for (const ShaderContract& shader : catalog)
	{
		plan.registeredShaderTypes.push_back(shader.shaderTypeId);
	}
	plan.shaders = SelectShadersForCook(settings, plan.dependencyManifest, catalog);
}

static const ShaderBackendDescriptor& ResolveBackendDescriptor(std::vector<ShaderBackendDescriptor>& backends, std::string_view name)
{
	const auto existing = std::ranges::find(backends, name, &ShaderBackendDescriptor::Name);
	if (existing != backends.end())
	{
		return *existing;
	}
	return backends.emplace_back(QueryShaderBackend(name));
}

static void BuildCompileJobs(const ShaderCookSettings& settings, const ShaderContractCatalog& catalog, ShaderCookPipelinePlan& plan)
{
	if (plan.shaders.empty())
	{
		return;
	}
	const ShaderCompileJobBuilder jobBuilder(catalog);
	std::vector<ShaderBackendDescriptor> backends;
	plan.jobs.reserve(plan.shaders.size() * settings.targets.size());
	for (std::size_t shaderIndex = 0; shaderIndex < plan.shaders.size(); ++shaderIndex)
	{
		const ShaderCookDesc& shader = plan.shaders[shaderIndex];
		for (const ShaderTarget target : settings.targets)
		{
			const std::string backendName = ResolveShaderBackendName(shader.sourcePath, target, settings.backendName);
			const ShaderBackendDescriptor& backend = ResolveBackendDescriptor(backends, backendName);
			ShaderCompileJob job = jobBuilder.Build(settings, shader, target, backend);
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

		if (!bInserted && (record->second.ShaderTypeName != job.Request.ShaderTypeName || record->second.VirtualSourcePath != job.Request.VirtualSourcePath))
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
		throw Diagnostics::Error(
		    "Shader dependency metadata does not cover the current registered catalog. Use Launcher Cook shaders (full) to rebuild all "
		    "shaders.");
	}
}

ShaderCookPipelinePlan BuildShaderCookPlan(const ShaderCookSettings& settings)
{
	ValidateTargets(settings.targets);
	ShaderCookPipelinePlan plan;
	plan.dependencyManifest = ReadDependencyManifest(settings);
	const ShaderContractCatalog catalog = BuildShaderContractCatalog();
	ValidateShaderContracts(catalog);
	SelectShaders(settings, catalog, plan);
	BuildCompileJobs(settings, catalog, plan);
	BuildDependencyManifest(plan);
	return plan;
}
