#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayout.h"

#include <algorithm>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct ParameterLayoutEntry final
{
	ShaderParameterDesc Parameter;
	std::uint32_t ValueAlignmentInBytes = 0;
	std::string_view ShaderName;
};

static std::uint32_t Category(const ShaderParameterDesc& parameter) noexcept
{
	return parameter.Kind == ShaderParameterSemanticKind::SamplerSet ? 2u : 1u;
}

static bool Matches(const ParameterLayoutEntry& current, const ShaderParameterDesc& incoming, std::uint32_t alignment) noexcept
{
	return current.Parameter.Kind == incoming.Kind && current.Parameter.ResourceDomain == incoming.ResourceDomain && current.Parameter.Access == incoming.Access
		&& current.Parameter.Sampler == incoming.Sampler && current.Parameter.ArrayCount == incoming.ArrayCount && current.Parameter.ValueSizeInBytes == incoming.ValueSizeInBytes
		&& current.Parameter.ValueLayoutHash == incoming.ValueLayoutHash && (current.Parameter.Kind != ShaderParameterSemanticKind::UniformData || current.ValueAlignmentInBytes == alignment);
}

ShaderStageVisibility GetDefaultShaderVisibility(ShaderStage stage) noexcept
{
	switch (stage)
	{
		case ShaderStage::Vertex:
			return ShaderStageVisibility::Vertex;
		case ShaderStage::Pixel:
			return ShaderStageVisibility::Pixel;
		case ShaderStage::Compute:
			return ShaderStageVisibility::Compute;
		case ShaderStage::RayGeneration:
		case ShaderStage::Miss:
		case ShaderStage::ClosestHit:
		case ShaderStage::AnyHit:
		case ShaderStage::Intersection:
		case ShaderStage::Callable:
			return ShaderStageVisibility::RayTracing;
		case ShaderStage::Geometry:
		case ShaderStage::Hull:
		case ShaderStage::Domain:
			return ShaderStageVisibility::AllGraphics;
		case ShaderStage::Count:
		default:
			return ShaderStageVisibility::None;
	}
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
		auto parameter = field.Parameter;
		parameter.Visibility = parameter.Visibility == ShaderStageVisibility::None ? GetDefaultShaderVisibility(shader.Stage) : parameter.Visibility;
		if (parameter.Name.empty() || parameter.ArrayCount == 0)
		{
			throw Diagnostics::Error(std::format("Shader '{}' contains an invalid parameter declaration.", shader.ShaderName));
		}
		const auto existing = std::ranges::find_if(entries, [&parameter](const ParameterLayoutEntry& entry) { return entry.Parameter.Name == parameter.Name; });
		if (existing == entries.end())
		{
			entries.push_back(ParameterLayoutEntry{.Parameter = std::move(parameter), .ValueAlignmentInBytes = field.ValueAlignmentInBytes, .ShaderName = shader.ShaderName});
		}
		else if (!Matches(*existing, parameter, field.ValueAlignmentInBytes))
		{
			throw Diagnostics::Error(std::format("Shaders '{}' and '{}' declare incompatible parameter '{}'.", existing->ShaderName, shader.ShaderName, parameter.Name));
		}
		else
		{
			existing->Parameter.Visibility |= parameter.Visibility;
		}
	}
}

ShaderParameterLayout BuildShaderPipelineParameterLayout(std::span<const ShaderRegistrationDesc* const> shaders)
{
	if (shaders.empty())
	{
		throw Diagnostics::Error("Shader parameter layout generation received no shader types.");
	}

	std::vector<ParameterLayoutEntry> entries;
	std::string debugName;
	for (const ShaderRegistrationDesc* shader : shaders)
	{
		if (shader == nullptr)
		{
			throw Diagnostics::Error("Shader parameter layout generation received an incomplete shader registration.");
		}
		if (!debugName.empty())
		{
			debugName += '+';
		}
		debugName += shader->ShaderName;
		AppendShaderParameters(*shader, entries);
	}

	ShaderParameterLayout layout(debugName.c_str());
	for (std::uint32_t category = 0; category < 3; ++category)
	{
		for (ParameterLayoutEntry& entry : entries)
		{
			if (Category(entry.Parameter) == category)
			{
				layout.AddParameter(std::move(entry.Parameter));
			}
		}
	}
	return layout;
}

ShaderParameterLayout BuildShaderParameterLayout(const ShaderRegistrationDesc& shader)
{
	const ShaderRegistrationDesc* shaders[] = {&shader};
	return BuildShaderPipelineParameterLayout(shaders);
}
