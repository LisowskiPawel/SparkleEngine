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
	return current.Parameter.Kind == incoming.Kind && current.Parameter.Sampler == incoming.Sampler && current.Parameter.ArrayCount == incoming.ArrayCount
		&& current.Parameter.ValueSizeInBytes == incoming.ValueSizeInBytes && current.Parameter.ValueLayoutHash == incoming.ValueLayoutHash
		&& (current.Parameter.Kind != ShaderParameterSemanticKind::UniformData || current.ValueAlignmentInBytes == alignment);
}

static void AppendShaderParameters(const ShaderRegistrationDesc& shader, std::vector<ParameterLayoutEntry>& entries)
{
	if (shader.GetParameterStructDescriptor == nullptr)
	{
		return;
	}
	const auto& descriptor = shader.GetParameterStructDescriptor();
	for (const ShaderParameterStructFieldDesc& field : descriptor.Fields)
	{
		const ShaderParameterDesc& parameter = field.Parameter;
		if (parameter.Name.empty() || parameter.ArrayCount == 0)
		{
			throw Diagnostics::Error(std::format("Shader '{}' contains an invalid parameter declaration.", shader.ShaderName));
		}
		const auto existing = std::ranges::find_if(entries, [&parameter](const ParameterLayoutEntry& entry) { return entry.Parameter.Name == parameter.Name; });
		if (existing == entries.end())
		{
			entries.push_back(ParameterLayoutEntry{.Parameter = parameter, .ValueAlignmentInBytes = field.ValueAlignmentInBytes, .ShaderName = shader.ShaderName});
		}
		else if (!Matches(*existing, parameter, field.ValueAlignmentInBytes))
		{
			throw Diagnostics::Error(std::format("Shaders '{}' and '{}' declare incompatible parameter '{}'.", existing->ShaderName, shader.ShaderName, parameter.Name));
		}
	}
}

std::vector<ShaderParameterDesc> BuildShaderPipelineParameterLayout(std::span<const ShaderRegistrationDesc* const> shaders)
{
	if (shaders.empty())
	{
		throw Diagnostics::Error("Shader parameter layout generation received no shader types.");
	}

	std::vector<ParameterLayoutEntry> entries;
	for (const ShaderRegistrationDesc* shader : shaders)
	{
		if (shader == nullptr)
		{
			throw Diagnostics::Error("Shader parameter layout generation received an incomplete shader registration.");
		}
		AppendShaderParameters(*shader, entries);
	}

	// Samplers follow every other parameter, and each group keeps the order of its declarations.
	std::ranges::stable_partition(entries, [](const ParameterLayoutEntry& entry) { return entry.Parameter.Kind != ShaderParameterSemanticKind::SamplerSet; });
	std::vector<ShaderParameterDesc> parameters;
	parameters.reserve(entries.size());
	for (ParameterLayoutEntry& entry : entries)
	{
		parameters.push_back(std::move(entry.Parameter));
	}
	return parameters;
}

std::vector<ShaderParameterDesc> BuildShaderParameterLayout(const ShaderRegistrationDesc& shader)
{
	const ShaderRegistrationDesc* shaders[] = {&shader};
	return BuildShaderPipelineParameterLayout(shaders);
}
