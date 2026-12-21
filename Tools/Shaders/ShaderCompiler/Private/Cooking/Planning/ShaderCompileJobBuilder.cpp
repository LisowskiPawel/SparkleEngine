#include "Cooking/Planning/ShaderCompileJobBuilder.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourceMountTable.h"
#include "Compiler/ShaderSourcePreprocessor.h"
#include "Cooking/Planning/ShaderCookPipelinePlan.h"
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

ShaderCompileJobBuilder::ShaderCompileJobBuilder(ShaderCookPipelinePlan& plan)
{
	for (const ShaderContract& shader : plan.catalog)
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
	for (std::size_t index = 0; index < m_descriptorBindings.size(); ++index)
	{
		const auto& name = m_descriptorBindings[index]->Name;
		const bool bDuplicateBefore = index > 0 && m_descriptorBindings[index - 1]->Name == name;
		const bool bDuplicateAfter = index + 1 < m_descriptorBindings.size() && m_descriptorBindings[index + 1]->Name == name;
		if (!bDuplicateBefore && !bDuplicateAfter)
		{
			plan.unambiguousBindingRemaps.push_back({.Name = name, .Set = 0, .Binding = static_cast<std::uint32_t>(index)});
		}
	}
}

ShaderCompileInputHash ShaderCompileJobBuilder::BuildInputHash(const PreparedShaderSource& source, std::uint64_t requestHash, std::uint64_t compilerVersion)
{
	std::uint64_t hash = Hash::kFnv64OffsetBasis;
	hash = Hash::ContinueFnv1a64Value(hash, source.ContentHash);
	hash = Hash::ContinueFnv1a64Value(hash, source.DependencyClosureHash);
	hash = Hash::ContinueFnv1a64Value(hash, requestHash);
	hash = Hash::ContinueFnv1a64(hash, kShaderCompilerName.data(), kShaderCompilerName.size());
	hash = Hash::ContinueFnv1a64Value(hash, compilerVersion);
	return Hash::FinalizeFnv1a64(hash);
}

ShaderDependencyRecord ShaderCompileJobBuilder::AppendJobs(
	const ShaderCookSettings& settings,
	const ShaderContract& shader,
	std::uint64_t compilerVersion,
	ShaderCookPipelinePlan& plan) const
{
	constexpr auto compilerFeatures = static_cast<std::uint32_t>(ShaderFeatureFlags::UsesInlineRayQuery) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesAccelerationStructure)
		| static_cast<std::uint32_t>(ShaderFeatureFlags::UsesDescriptorIndexing);
	const bool bHasDeclaredBindings = !shader.parameterLayout.GetParameters().empty();
	const auto& remaps = bHasDeclaredBindings ? plan.bindingRemaps.emplace_back(BuildDescriptorBindingRemaps(shader)) : plan.unambiguousBindingRemaps;
	ShaderCompileRequest request{
		.Shader = shader,
		.Settings = settings,
		.VirtualSourcePath = ShaderSourceMountTable::WorkspaceMounts().CanonicalizeVirtualPath(shader.Registration.SourcePath),
		.Target = settings.targets.front(),
		.CompilerFeatures = static_cast<ShaderFeatureFlags>(static_cast<std::uint32_t>(shader.Registration.Features) & compilerFeatures),
		.DescriptorBindingRemaps = remaps
	};
	try
	{
		const std::string sourcePath = Strings::ToLowerCopy(request.VirtualSourcePath);
		if (!sourcePath.ends_with(".hlsl"))
		{
			throw Diagnostics::Error("Shader cooking requires an HLSL source file.");
		}

		const auto& source = plan.sources.Prepare(request);
		for (const ShaderTarget target : settings.targets)
		{
			request.Target = target;
			const auto requestHash = HashShaderCompileRequest(request);
			plan.jobs.push_back({
				.Request = request,
				.Source = source,
				.BackendVersion = compilerVersion,
				.RequestHash = requestHash,
				.InputHash = BuildInputHash(source, requestHash, compilerVersion)
			});
		}

		return {
			.ShaderTypeName = std::string(shader.Registration.ShaderName),
			.VirtualSourcePath = request.VirtualSourcePath,
			.VirtualDependencies = source.VirtualDependencies
		};
	}
	catch (const Diagnostics::Error& error)
	{
		const std::string requestDescription = FormatShaderCompileRequest(request);
		throw Diagnostics::Error(std::format("Failed to plan {} - {}", requestDescription, error.what()));
	}
}

std::vector<ShaderDescriptorBindingRemap> ShaderCompileJobBuilder::BuildDescriptorBindingRemaps(const ShaderContract& shader) const
{
	std::vector<ShaderDescriptorBindingRemap> remaps;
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

		remaps.push_back(
			ShaderDescriptorBindingRemap{.Name = parameter.Name, .Set = 0, .Binding = static_cast<std::uint32_t>(std::distance(m_descriptorBindings.begin(), found))});
	}
	return remaps;
}
