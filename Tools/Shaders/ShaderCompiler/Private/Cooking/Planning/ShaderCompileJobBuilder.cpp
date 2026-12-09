#include "PCH.h"

#include "Cooking/Planning/ShaderCompileJobBuilder.h"

#include "Compiler/ShaderCompileProfile.h"
#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourceMountTable.h"
#include "Compiler/ShaderSourcePreprocessor.h"
#include "Cooking/Planning/Identity/ShaderCompileRequestHasher.h"
#include "Cooking/ShaderCookSettings.h"
#include "Cooking/ShaderCookDiagnostics.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

static auto GetDescriptorBindingIdentity(const PassParameterDesc* parameter) noexcept
{
	return std::tie(parameter->Name, parameter->Kind, parameter->ResourceDomain, parameter->Access);
}

ShaderCompileJobBuilder::ShaderCompileJobBuilder(const ShaderContractCatalog& catalog)
{
	for (const ShaderContract& shader : catalog)
	{
		for (const PassParameterDesc& parameter : shader.parameterLayout.GetParameters())
		{
			if (parameter.Kind != ShaderParameterSemanticKind::RenderTarget && parameter.Kind != ShaderParameterSemanticKind::DepthTarget)
			{
				m_descriptorBindings.push_back(&parameter);
			}
		}
	}

	std::ranges::sort(m_descriptorBindings, {}, GetDescriptorBindingIdentity);
	const auto duplicates = std::ranges::unique(m_descriptorBindings, {}, GetDescriptorBindingIdentity);
	m_descriptorBindings.erase(duplicates.begin(), duplicates.end());
}

ShaderCompileInputHash ShaderCompileJobBuilder::BuildInputHash(std::uint64_t sourceContentHash, std::uint64_t dependencyClosureHash, std::uint64_t requestHash, std::uint64_t compilerVersion)
{
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	hash = Hash::ContinueFnv1a64Value(hash, sourceContentHash);
	hash = Hash::ContinueFnv1a64Value(hash, dependencyClosureHash);
	hash = Hash::ContinueFnv1a64Value(hash, requestHash);
	hash = Hash::ContinueFnv1a64(hash, kShaderCompilerName.data(), kShaderCompilerName.size());
	hash = Hash::ContinueFnv1a64Value(hash, compilerVersion);
	return Hash::FinalizeFnv1a64(hash);
}

ShaderCompileJob ShaderCompileJobBuilder::Build(const ShaderCookSettings& settings, const ShaderCookDesc& shader, ShaderTarget target, std::uint64_t compilerVersion) const
{
	ShaderCompileRequest request = BuildRequest(settings, shader, target);
	try
	{
		const std::string sourcePath = Strings::ToLowerCopy(request.VirtualSourcePath);
		if (!sourcePath.ends_with(".hlsl"))
		{
			throw Diagnostics::Error("Shader cooking requires an HLSL source file.");
		}

		ShaderSourceDependencies dependencies = PrepareShaderSource(request);
		const std::uint64_t sourceHash = Hash::Fnv1a64(request.SourceCode);
		const std::uint64_t requestHash = HashShaderCompileRequest(request);
		std::string targetProfile = BuildShaderTargetProfile(request);
		const ShaderCompileInputHash inputHash = BuildInputHash(sourceHash, dependencies.closureHash, requestHash, compilerVersion);

		return ShaderCompileJob{
		    .Request = std::move(request),
		    .TargetProfile = std::move(targetProfile),
		    .BackendVersion = compilerVersion,
		    .SourceContentHash = sourceHash,
		    .DependencyClosureHash = dependencies.closureHash,
		    .RequestHash = requestHash,
		    .InputHash = inputHash,
		    .VirtualDependencies = std::move(dependencies.virtualPaths)};
	}
	catch (const Diagnostics::Error& error)
	{
		const std::string requestDescription = FormatShaderCompileRequest(request);
		throw Diagnostics::Error(std::format("Failed to plan {} - {}", requestDescription, error.what()));
	}
}

ShaderCompileRequest ShaderCompileJobBuilder::BuildRequest(const ShaderCookSettings& settings, const ShaderCookDesc& shader, ShaderTarget target) const
{
	ShaderCompileRequest request(ShaderSourceMountTable::WorkspaceMounts());
	request.ShaderType = shader.shaderTypeId;
	request.ShaderTypeName = shader.shaderTypeName;
	request.VirtualSourcePath = request.SourceMounts.get().CanonicalizeVirtualPath(shader.sourcePath);
	request.EntryPoint = shader.entryPoint;
	request.Stage = shader.stage;
	request.Target = target;
	request.UnitKind = IsRayTracingShaderStage(shader.stage) ? ShaderCompileUnitKind::Library : ShaderCompileUnitKind::EntryPoint;
	request.RequiredFeatures = BuildRequiredFeatures(shader.features);
	if (IsRayTracingShaderStage(shader.stage))
	{
		request.RequiredFeatures |= ShaderCompileFeatureFlags::RayTracingPipeline;
	}

	request.ParameterStruct = shader.parameterStruct;
	request.bEnableDebugInfo = settings.bEnableDebugInfo;
	request.bEnableOptimizations = settings.bEnableOptimizations;
	request.bTreatWarningsAsErrors = settings.bTreatWarningsAsErrors;
	request.bStripDebugInfo = settings.bStripDebugInfo;
	AppendDescriptorBindingRemaps(shader, request);
	return request;
}

void ShaderCompileJobBuilder::AppendDescriptorBindingRemaps(const ShaderCookDesc& shader, ShaderCompileRequest& request) const
{
	if (shader.parameterLayout.GetParameters().empty())
	{
		for (std::size_t index = 0; index < m_descriptorBindings.size(); ++index)
		{
			const PassParameterDesc& binding = *m_descriptorBindings[index];
			const bool bDuplicateBefore = index > 0 && m_descriptorBindings[index - 1]->Name == binding.Name;
			const bool bDuplicateAfter = index + 1 < m_descriptorBindings.size() && m_descriptorBindings[index + 1]->Name == binding.Name;
			if (!bDuplicateBefore && !bDuplicateAfter)
			{
				request.DescriptorBindingRemaps.push_back(ShaderDescriptorBindingRemap{.Name = binding.Name, .Set = 0, .Binding = static_cast<std::uint32_t>(index)});
			}
		}
		return;
	}

	for (const PassParameterDesc& parameter : shader.parameterLayout.GetParameters())
	{
		if (parameter.Kind == ShaderParameterSemanticKind::RenderTarget || parameter.Kind == ShaderParameterSemanticKind::DepthTarget)
		{
			continue;
		}

		const auto identity = GetDescriptorBindingIdentity(&parameter);
		const auto found = std::ranges::lower_bound(m_descriptorBindings, identity, {}, GetDescriptorBindingIdentity);
		if (found == m_descriptorBindings.end() || GetDescriptorBindingIdentity(*found) != identity)
		{
			throw Diagnostics::Error(std::format("Shader parameter '{}' is missing from the global binding assignment.", parameter.Name));
		}

		request.DescriptorBindingRemaps.push_back(
		    ShaderDescriptorBindingRemap{.Name = parameter.Name, .Set = 0, .Binding = static_cast<std::uint32_t>(std::distance(m_descriptorBindings.begin(), found))});
	}
}

ShaderCompileFeatureFlags ShaderCompileJobBuilder::BuildRequiredFeatures(ShaderFeatureFlags features) noexcept
{
	ShaderCompileFeatureFlags result = ShaderCompileFeatureFlags::None;
	if (HasShaderFeature(features, ShaderFeatureFlags::UsesInlineRayQuery))
	{
		result |= ShaderCompileFeatureFlags::InlineRayQuery;
	}
	if (HasShaderFeature(features, ShaderFeatureFlags::UsesAccelerationStructure))
	{
		result |= ShaderCompileFeatureFlags::AccelerationStructure;
	}
	if (HasShaderFeature(features, ShaderFeatureFlags::UsesDescriptorIndexing))
	{
		result |= ShaderCompileFeatureFlags::DescriptorIndexing;
	}
	return result;
}
