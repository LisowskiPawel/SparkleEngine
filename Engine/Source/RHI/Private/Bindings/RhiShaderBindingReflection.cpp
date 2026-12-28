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
		{
			const bool bIsPushConstantBlock = kind == CookedShaderResourceKind::ConstantBuffer || kind == CookedShaderResourceKind::PushConstantBlock;
			return bIsPushConstantBlock;
		}

		case ShaderParameterSemanticKind::ReadTexture:
		{
			const bool bIsTexture = kind == CookedShaderResourceKind::Texture;
			return bIsTexture;
		}

		case ShaderParameterSemanticKind::ReadBuffer:
		{
			const bool bStructuredOrByteAddress = kind == CookedShaderResourceKind::StructuredBuffer || kind == CookedShaderResourceKind::ByteAddressBuffer;
			const bool bResourceKindMatches = bStructuredOrByteAddress || kind == CookedShaderResourceKind::TypedBuffer;
			return bResourceKindMatches;
		}

		case ShaderParameterSemanticKind::AccelerationStructure:
		{
			const bool bIsAccelerationStructure = kind == CookedShaderResourceKind::AccelerationStructure;
			return bIsAccelerationStructure;
		}

		case ShaderParameterSemanticKind::RWTexture:
		{
			const bool bIsRWTexture = kind == CookedShaderResourceKind::RWTexture;
			return bIsRWTexture;
		}

		case ShaderParameterSemanticKind::RWBuffer:
		{
			const bool bStructuredOrByteAddress = kind == CookedShaderResourceKind::RWStructuredBuffer || kind == CookedShaderResourceKind::RWByteAddressBuffer;
			const bool bIsResourceKindMatches = bStructuredOrByteAddress || kind == CookedShaderResourceKind::RWTypedBuffer;
			return bIsResourceKindMatches;
		}

		case ShaderParameterSemanticKind::SamplerSet:
		{
			const bool bIsSampler = kind == CookedShaderResourceKind::Sampler;
			return bIsSampler;
		}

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
			[point](const RhiReflectedBindingLocation& value)
			{
				const bool bMatches = value.BindingPoint.Set == point.Set && value.BindingPoint.Binding == point.Binding;
				return bMatches;
			});

		const bool bMissingExisting = existing == locations.end();
		if (bMissingExisting)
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
	const auto parameterCount = desc.Parameters.size();
	bindings.reserve(parameterCount);
	std::vector<RhiReflectedBindingLocation> locations;
	const auto shaderCount = desc.Shaders.size();
	locations.reserve(shaderCount);
	for (const ShaderParameterDesc& parameter : desc.Parameters)
	{
		const auto type = ResolveCompiledBindingType(parameter.Kind);
		const bool bHasType = static_cast<bool>(type);
		if (!bHasType)
		{
			continue;
		}

		locations.clear();
		for (const ResolvedShader& shader : desc.Shaders)
		{
			const bool bShaderValid = shader.IsValid();
			if (!bShaderValid)
			{
				Fail("Binding reflection received an unresolved shader reference.");
			}

			CollectBindingLocations(shader, parameter.Name, parameter.Kind, locations);
		}

		const bool bInvalidLocationCount = locations.empty() || locations.size() > maximumLocationsPerParameter;
		if (bInvalidLocationCount)
		{
			const auto locationCount = locations.size();
			const std::string message = std::format("Shader parameter '{}' resolves to {} descriptor locations, expected one to {}.", parameter.Name, locationCount, maximumLocationsPerParameter);
			Fail(message);
		}

		const bool bUniform = parameter.Kind == ShaderParameterSemanticKind::UniformData;
		assert(!bUniform || parameter.ValueSizeInBytes > 0);
		const auto descriptorCount = bUniform || *type == RhiBindingType::AccelerationStructure ? 1u : parameter.ArrayCount;
		const bool bInvalidSampler = *type == RhiBindingType::ImmutableSampler && descriptorCount != 1;
		if (bInvalidSampler)
		{
			const std::string message = std::format("Shader parameter '{}' must declare a single immutable sampler.", parameter.Name);
			Fail(message);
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
