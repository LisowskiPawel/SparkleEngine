#include "Cooking/Planning/ShaderCompileJobBuilder.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourceMountTable.h"
#include "Compiler/ShaderSourcePreprocessor.h"
#include "Cooking/Planning/Dependencies/ShaderDependencyManifest.h"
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
	std::size_t shaderIndex,
	std::uint64_t compilerVersion,
	ShaderSourceSnapshot& sources,
	std::vector<ShaderCompileJob>& jobs) const
{
	auto request = BuildRequest(settings, shader);
	try
	{
		const std::string sourcePath = Strings::ToLowerCopy(request.VirtualSourcePath);
		if (!sourcePath.ends_with(".hlsl"))
		{
			throw Diagnostics::Error("Shader cooking requires an HLSL source file.");
		}

		const auto& source = sources.Prepare(request);
		for (const ShaderTarget target : settings.targets)
		{
			request.Target = target;
			const auto requestHash = HashShaderCompileRequest(request);
			jobs.push_back({
				.Request = request,
				.Source = source,
				.BackendVersion = compilerVersion,
				.RequestHash = requestHash,
				.InputHash = BuildInputHash(source, requestHash, compilerVersion),
				.ShaderIndex = shaderIndex
			});
		}

		return {
			.ShaderTypeName = request.ShaderTypeName,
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

ShaderCompileRequest ShaderCompileJobBuilder::BuildRequest(const ShaderCookSettings& settings, const ShaderContract& shader) const
{
	ShaderCompileRequest request;
	request.ShaderType = shader.shaderTypeId;
	request.ShaderTypeName = shader.shaderName;
	request.VirtualSourcePath = ShaderSourceMountTable::WorkspaceMounts().CanonicalizeVirtualPath(shader.sourcePath);
	request.EntryPoint = shader.entryPoint;
	request.Stage = shader.stage;
	request.Target = settings.targets.front();
	constexpr auto compilerFeatures = static_cast<std::uint32_t>(ShaderFeatureFlags::UsesInlineRayQuery) | static_cast<std::uint32_t>(ShaderFeatureFlags::UsesAccelerationStructure)
		| static_cast<std::uint32_t>(ShaderFeatureFlags::UsesDescriptorIndexing);
	request.CompilerFeatures = static_cast<ShaderFeatureFlags>(static_cast<std::uint32_t>(shader.features) & compilerFeatures);

	request.ParameterStruct = shader.parameterStruct;
	request.bEnableDebugInfo = settings.bEnableDebugInfo;
	request.bEnableOptimizations = settings.bEnableOptimizations;
	request.bTreatWarningsAsErrors = settings.bTreatWarningsAsErrors;
	request.bStripDebugInfo = settings.bStripDebugInfo;
	AppendDescriptorBindingRemaps(shader, request);
	return request;
}

void ShaderCompileJobBuilder::AppendDescriptorBindingRemaps(const ShaderContract& shader, ShaderCompileRequest& request) const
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
