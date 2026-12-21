#include "Bindings/RhiShaderBindingReflection.h"
#include "Shaders/GlobalShaderMap.h"
#include "Shaders/ResolvedShader.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "ShaderParameters/PassParameterLayout.h"

#include <format>
#include <cassert>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rhiShaderBindingReflectionLogger, "RHI.ShaderBindingReflection");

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

std::optional<CompiledBindingType> ResolveCompiledBindingType(ShaderParameterSemanticKind kind, bool bInlineUniformData) noexcept
{
	switch (kind)
	{
		case ShaderParameterSemanticKind::UniformData:
			return bInlineUniformData ? CompiledBindingType::PushConstants : CompiledBindingType::ConstantBuffer;
		case ShaderParameterSemanticKind::ReadTexture:
		case ShaderParameterSemanticKind::ReadBuffer:
			return CompiledBindingType::ReadOnlyResourceTable;
		case ShaderParameterSemanticKind::AccelerationStructure:
			return CompiledBindingType::AccelerationStructure;
		case ShaderParameterSemanticKind::RWTexture:
		case ShaderParameterSemanticKind::RWBuffer:
			return CompiledBindingType::ReadWriteResourceTable;
		case ShaderParameterSemanticKind::SamplerSet:
			return CompiledBindingType::SamplerTable;
		case ShaderParameterSemanticKind::RenderTarget:
		case ShaderParameterSemanticKind::DepthTarget:
			return std::nullopt;
		default:
			assert(false);
			return std::nullopt;
	}
}

std::vector<RhiReflectedBindingLocation> ResolveShaderBindingLocations(
	std::span<const ResolvedShader> shaders,
	const PassParameterLayout& parameterLayout,
	std::string_view bindingName,
	ShaderParameterSemanticKind semanticKind)
{
	if (!parameterLayout.HasParameter(bindingName))
	{
		Fail(std::format("Shader binding '{}' has no matching parameter in layout '{}'.", bindingName, parameterLayout.GetDebugName()));
	}
	std::vector<RhiReflectedBindingLocation> locations;
	for (const ResolvedShader& shader : shaders)
	{
		if (!shader.IsValid())
		{
			Fail("Binding reflection received an unresolved shader reference.");
		}
		CollectBindingLocations(shader, bindingName, semanticKind, locations);
	}
	if (locations.empty())
	{
		Fail(std::format("Shader parameter '{}' did not resolve to reflected code.", bindingName));
	}
	return locations;
}
