// Translates neutral shader stages into their Vulkan values.

#include "Vulkan/VulkanTypeConversions.h"

VkShaderStageFlagBits VulkanTypeConversions::ToVkShaderStage(ShaderStage stage) noexcept
{
	switch (stage)
	{
		case ShaderStage::Vertex:
			return VK_SHADER_STAGE_VERTEX_BIT;
		case ShaderStage::Pixel:
			return VK_SHADER_STAGE_FRAGMENT_BIT;
		case ShaderStage::Compute:
			return VK_SHADER_STAGE_COMPUTE_BIT;
		case ShaderStage::Geometry:
			return VK_SHADER_STAGE_GEOMETRY_BIT;
		case ShaderStage::Hull:
			return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
		case ShaderStage::Domain:
			return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
		case ShaderStage::RayGeneration:
			return VK_SHADER_STAGE_RAYGEN_BIT_KHR;
		case ShaderStage::Miss:
			return VK_SHADER_STAGE_MISS_BIT_KHR;
		case ShaderStage::ClosestHit:
			return VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
		case ShaderStage::AnyHit:
			return VK_SHADER_STAGE_ANY_HIT_BIT_KHR;
		case ShaderStage::Intersection:
			return VK_SHADER_STAGE_INTERSECTION_BIT_KHR;
		case ShaderStage::Callable:
			return VK_SHADER_STAGE_CALLABLE_BIT_KHR;
		case ShaderStage::Count:
		default:
			return VK_SHADER_STAGE_ALL;
	}
}

VkShaderStageFlags VulkanTypeConversions::ToVkShaderStages(ShaderStageMask visibilityMask) noexcept
{
	VkShaderStageFlags result = 0;
	const bool bUsesVertex = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Vertex);
	if (bUsesVertex)
	{
		result |= VK_SHADER_STAGE_VERTEX_BIT;
	}

	const bool bUsesPixel = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Pixel);
	if (bUsesPixel)
	{
		result |= VK_SHADER_STAGE_FRAGMENT_BIT;
	}

	const bool bUsesCompute = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Compute);
	if (bUsesCompute)
	{
		result |= VK_SHADER_STAGE_COMPUTE_BIT;
	}

	const bool bUsesRayGeneration = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::RayGeneration);
	if (bUsesRayGeneration)
	{
		result |= VK_SHADER_STAGE_RAYGEN_BIT_KHR;
	}

	const bool bUsesMiss = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Miss);
	if (bUsesMiss)
	{
		result |= VK_SHADER_STAGE_MISS_BIT_KHR;
	}

	const bool bUsesClosestHit = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::ClosestHit);
	if (bUsesClosestHit)
	{
		result |= VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
	}

	const bool bUsesAnyHit = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::AnyHit);
	if (bUsesAnyHit)
	{
		result |= VK_SHADER_STAGE_ANY_HIT_BIT_KHR;
	}

	const bool bUsesIntersection = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Intersection);
	if (bUsesIntersection)
	{
		result |= VK_SHADER_STAGE_INTERSECTION_BIT_KHR;
	}

	const bool bUsesCallable = HasAnyShaderStageMask(visibilityMask, ShaderStageMask::Callable);
	if (bUsesCallable)
	{
		result |= VK_SHADER_STAGE_CALLABLE_BIT_KHR;
	}

	const auto vkShaderStages = result != 0 ? result : VK_SHADER_STAGE_ALL;
	return vkShaderStages;
}
