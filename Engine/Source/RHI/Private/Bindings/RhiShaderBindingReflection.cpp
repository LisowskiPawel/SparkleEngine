// Turns the reflection of cooked shaders into the binding layout that their pipeline needs.

#include "Bindings/RhiShaderBindingReflection.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterDesc.h"

#include <cassert>
#include <format>
#include <optional>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rhiShaderBindingReflectionLogger, "RHI.ShaderBindingReflection");

struct RhiReflectedBindingLocation final
{
	RhiBindingPoint BindingPoint = {};
	ShaderStageMask VisibilityMask = ShaderStageMask::None;
};

static bool ResourceKindMatches(CookedShaderResourceKind kind, ShaderParameterSemanticKind semanticKind) noexcept
{
	switch (semanticKind)
	{
		case ShaderParameterSemanticKind::UniformData:
			return kind == CookedShaderResourceKind::ConstantBuffer || kind == CookedShaderResourceKind::PushConstantBlock;
		case ShaderParameterSemanticKind::ReadTexture:
			return kind == CookedShaderResourceKind::Texture;
		case ShaderParameterSemanticKind::ReadBuffer:
			return kind == CookedShaderResourceKind::StructuredBuffer || kind == CookedShaderResourceKind::ByteAddressBuffer || kind == CookedShaderResourceKind::TypedBuffer;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return kind == CookedShaderResourceKind::AccelerationStructure;
		case ShaderParameterSemanticKind::RWTexture:
			return kind == CookedShaderResourceKind::RWTexture;
		case ShaderParameterSemanticKind::RWBuffer:
			return kind == CookedShaderResourceKind::RWStructuredBuffer || kind == CookedShaderResourceKind::RWByteAddressBuffer || kind == CookedShaderResourceKind::RWTypedBuffer;
		case ShaderParameterSemanticKind::SamplerSet:
			return kind == CookedShaderResourceKind::Sampler;
		default:
			return false;
	}
}

[[noreturn]] static void Fail(std::string_view message)
{
	Diagnostics::Fatal(g_rhiShaderBindingReflectionLogger, __FILE__, __LINE__, message);
}

static void CollectBindingLocations(const ResolvedShader& shader, std::string_view bindingName, ShaderParameterSemanticKind semanticKind, std::vector<RhiReflectedBindingLocation>& locations)
{
	for (const CookedShaderResourceBindingRecord& resource : shader.Map->GetResourceBindings(*shader.Entry))
	{
		const bool bReflectedBindingMismatch = !ResourceKindMatches(resource.Kind, semanticKind)
			|| shader.Map->ResolveString(ShaderMapStringRef{resource.NameOffsetInBytes, resource.NameSizeInBytes}) != bindingName;

		if (bReflectedBindingMismatch)
		{
			continue;
		}

		const RhiBindingPoint point{.Set = resource.Set, .Binding = resource.Slot};

		const auto existing = std::ranges::find_if(
			locations,
			[point](const RhiReflectedBindingLocation& value) { return value.BindingPoint.Set == point.Set && value.BindingPoint.Binding == point.Binding; });

		if (existing == locations.end())
		{
			locations.push_back(RhiReflectedBindingLocation{.BindingPoint = point, .VisibilityMask = ToShaderStageMask(shader.Entry->Stage)});
		}
		else
		{
			existing->VisibilityMask |= ToShaderStageMask(shader.Entry->Stage);
		}
	}
}

static std::optional<RhiBindingType> ResolveCompiledBindingType(ShaderParameterSemanticKind kind) noexcept
{
	switch (kind)
	{
		case ShaderParameterSemanticKind::UniformData:
			return RhiBindingType::ConstantBuffer;
		case ShaderParameterSemanticKind::ReadTexture:
		case ShaderParameterSemanticKind::ReadBuffer:
			return RhiBindingType::ReadOnlyResourceTable;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return RhiBindingType::AccelerationStructure;
		case ShaderParameterSemanticKind::RWTexture:
		case ShaderParameterSemanticKind::RWBuffer:
			return RhiBindingType::ReadWriteResourceTable;
		case ShaderParameterSemanticKind::SamplerSet:
			return RhiBindingType::ImmutableSampler;
		default:
			assert(false);
			return std::nullopt;
	}
}

std::vector<RhiBindingLayoutItem> CompileReflectedBindings(const RhiBindingLayoutDesc& desc, std::size_t maximumLocationsPerParameter)
{
	assert(!desc.Shaders.empty());
	std::vector<RhiBindingLayoutItem> bindings;
	bindings.reserve(desc.Parameters.size());
	std::vector<RhiReflectedBindingLocation> locations;
	locations.reserve(desc.Shaders.size());
	for (const ShaderParameterDesc& parameter : desc.Parameters)
	{
		const auto type = ResolveCompiledBindingType(parameter.Kind);
		if (!type)
		{
			continue;
		}
		locations.clear();
		for (const ResolvedShader& shader : desc.Shaders)
		{
			if (!shader.IsValid())
			{
				Fail("Binding reflection received an unresolved shader reference.");
			}
			CollectBindingLocations(shader, parameter.Name, parameter.Kind, locations);
		}
		if (locations.empty() || locations.size() > maximumLocationsPerParameter)
		{
			Fail(std::format("Shader parameter '{}' resolves to {} descriptor locations, expected one to {}.", parameter.Name, locations.size(), maximumLocationsPerParameter));
		}
		const bool bUniform = parameter.Kind == ShaderParameterSemanticKind::UniformData;
		assert(!bUniform || parameter.ValueSizeInBytes > 0);
		const auto descriptorCount = bUniform || *type == RhiBindingType::AccelerationStructure ? 1u : parameter.ArrayCount;
		if (*type == RhiBindingType::ImmutableSampler && descriptorCount != 1)
		{
			Fail(std::format("Shader parameter '{}' must declare a single immutable sampler.", parameter.Name));
		}
		for (const RhiReflectedBindingLocation& location : locations)
		{
			bindings.push_back(
				{.Name = parameter.Name,
					.Type = *type,
					.SemanticKind = parameter.Kind,
					.BindingIndex = static_cast<std::uint32_t>(bindings.size()),
					.BindingPoint = location.BindingPoint,
					.VisibilityMask = location.VisibilityMask,
					.DescriptorCount = descriptorCount,
					.Sampler = parameter.Sampler});
		}
	}
	return bindings;
}
