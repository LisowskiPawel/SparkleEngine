// Builds the parameter layout that the registered shaders of a pipeline share.

#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"

#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include <algorithm>
#include <format>
#include <string>
#include <string_view>
#include <utility>

struct ParameterLayoutEntry final
{
	ShaderParameterDesc Parameter;
	std::uint32_t ValueAlignmentInBytes = 0;
	std::string_view ShaderName;
};

static bool Matches(const ParameterLayoutEntry& current, const ShaderParameterDesc& incoming, std::uint32_t alignment) noexcept
{
	const auto& parameter = current.Parameter;
	const bool bKindMatches = parameter.Kind == incoming.Kind && parameter.Sampler == incoming.Sampler;
	const bool bBindingMatches = bKindMatches && parameter.ArrayCount == incoming.ArrayCount;
	const bool bValueMatches = parameter.ValueSizeInBytes == incoming.ValueSizeInBytes && parameter.ValueLayoutHash == incoming.ValueLayoutHash;
	const bool bAlignmentMatches = parameter.Kind != ShaderParameterSemanticKind::UniformData || current.ValueAlignmentInBytes == alignment;
	const bool bLayoutMatches = bValueMatches && bAlignmentMatches;
	const bool bMatches = bBindingMatches && bLayoutMatches;
	return bMatches;
}

static void AppendShaderParameters(const ShaderRegistrationDesc& shader, std::vector<ParameterLayoutEntry>& entries)
{
	const bool bMissingGetParameterStructDescriptor = shader.GetParameterStructDescriptor == nullptr;
	if (bMissingGetParameterStructDescriptor)
	{
		return;
	}

	const auto& descriptor = shader.GetParameterStructDescriptor();
	for (const ShaderParameterStructFieldDesc& field : descriptor.Fields)
	{
		const ShaderParameterDesc& parameter = field.Parameter;
		const bool bInvalidParameter = parameter.Name.empty() || parameter.ArrayCount == 0;
		if (bInvalidParameter)
		{
			const std::string message = std::format("Shader '{}' contains an invalid parameter declaration.", shader.ShaderName);
			throw Diagnostics::Error(message);
		}

		const auto existing = std::ranges::find_if(
			entries,
			[&parameter](const ParameterLayoutEntry& entry)
			{
				const bool bMatches = entry.Parameter.Name == parameter.Name;
				return bMatches;
			});
		const bool bMissingExisting = existing == entries.end();
		if (bMissingExisting)
		{
			entries.push_back(ParameterLayoutEntry{.Parameter = parameter, .ValueAlignmentInBytes = field.ValueAlignmentInBytes, .ShaderName = shader.ShaderName});
		}
		else
		{
			const bool bMatches = Matches(*existing, parameter, field.ValueAlignmentInBytes);
			if (!bMatches)
			{
				const std::string message = std::format("Shaders '{}' and '{}' declare incompatible parameter '{}'.", existing->ShaderName, shader.ShaderName, parameter.Name);
				throw Diagnostics::Error(message);
			}
		}
	}
}

std::vector<ShaderParameterDesc> BuildShaderPipelineParameterLayout(std::span<const ShaderRegistrationDesc* const> shaders)
{
	const bool bShadersEmpty = shaders.empty();
	if (bShadersEmpty)
	{
		throw Diagnostics::Error("Shader parameter layout generation received no shader types.");
	}

	std::vector<ParameterLayoutEntry> entries;
	for (const ShaderRegistrationDesc* shader : shaders)
	{
		const bool bMissingShader = shader == nullptr;
		if (bMissingShader)
		{
			throw Diagnostics::Error("Shader parameter layout generation received an incomplete shader registration.");
		}

		AppendShaderParameters(*shader, entries);
	}

	// Samplers follow every other parameter, and each group keeps the order of its declarations.
	std::ranges::stable_partition(
		entries,
		[](const ParameterLayoutEntry& entry)
		{
			const bool bMatches = entry.Parameter.Kind != ShaderParameterSemanticKind::SamplerSet;
			return bMatches;
		});

	std::vector<ShaderParameterDesc> parameters;
	const auto entryCount = entries.size();
	parameters.reserve(entryCount);
	for (ParameterLayoutEntry& entry : entries)
	{
		parameters.push_back(std::move(entry.Parameter));
	}

	return parameters;
}

std::vector<ShaderParameterDesc> BuildShaderParameterLayout(const ShaderRegistrationDesc& shader)
{
	const ShaderRegistrationDesc* shaders[] = {&shader};
	auto shaderParameterLayout = BuildShaderPipelineParameterLayout(shaders);
	return shaderParameterLayout;
}
