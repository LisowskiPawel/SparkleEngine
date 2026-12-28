// Translates neutral formats and pipeline states into their Vulkan values.

#pragma once

#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceState.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Shaders/ShaderStage.h"
#include "Vulkan/VulkanIncludes.h"

enum class ShaderParameterSemanticKind : std::uint8_t;

enum class VulkanTransitionTargets : std::uint8_t
{
	ImageOnly,
	BufferOnly,
	ImageAndBuffer
};

struct VulkanResourceStateMapping final
{
	VkPipelineStageFlags2 StageMask = VK_PIPELINE_STAGE_2_NONE;
	VkAccessFlags2 AccessMask = VK_ACCESS_2_NONE;
	VkImageLayout ImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VulkanTransitionTargets Targets = VulkanTransitionTargets::ImageOnly;
};

class VulkanTypeConversions final
{
public:
	VulkanTypeConversions() = delete;

	static VkDescriptorType ToVkDescriptorType(ShaderParameterSemanticKind semanticKind) noexcept;
	static VkFormat ToVkFormat(PixelFormat format) noexcept;
	static VkIndexType ToVkIndexType(RhiIndexFormat format) noexcept;

	static VkAccelerationStructureGeometryKHR BuildTriangleGeometry(const RhiRayTracingGeometryDesc& geometry, VkDeviceAddress vertices = 0, VkDeviceAddress indices = 0) noexcept;
	static VkAccelerationStructureGeometryKHR BuildInstanceGeometry(VkDeviceAddress instances = 0) noexcept;
	static VkAccelerationStructureBuildGeometryInfoKHR BuildAccelerationStructureInfo(
		const VkAccelerationStructureGeometryKHR& geometry,
		VkAccelerationStructureTypeKHR type,
		RhiTlasBuildMode mode = RhiTlasBuildMode::Build,
		VkAccelerationStructureKHR destination = VK_NULL_HANDLE,
		VkDeviceAddress scratch = 0) noexcept;

	static VkCompareOp ToVkCompareOp(RhiCompareOp op) noexcept;
	static VkCullModeFlags ToVkCullModeFlags(RhiCullMode cullMode) noexcept;
	static VkPrimitiveTopology ToVkPrimitiveTopology(RhiPrimitiveTopology topology) noexcept;

	static VkShaderStageFlagBits ToVkShaderStage(ShaderStage stage) noexcept;
	static VkShaderStageFlags ToVkShaderStages(ShaderStageMask visibilityMask) noexcept;
	static VulkanResourceStateMapping ToResourceStateMapping(RhiResourceState state, RhiQueueType queue = RhiQueueType::Graphics) noexcept;

	static VkBufferCreateInfo BuildBufferCreateInfo(const RhiBufferResourceDesc& desc, VkBufferUsageFlags extraUsage = 0) noexcept;
	static VkImageCreateInfo BuildTextureCreateInfo(const RhiTextureResourceDesc& desc, VkImageUsageFlags extraUsage = 0) noexcept;
	static VkImageAspectFlags ResolveAspectMask(PixelFormat format) noexcept;
};
