#include "Vulkan/RayTracing/VulkanAccelerationStructureCommands.h"
#include "Vulkan/VulkanTypeConversions.h"

static void RecordMemoryBarrier(VkCommandBuffer commandBuffer, const VkMemoryBarrier2& barrier) noexcept
{
	const VkDependencyInfo dependencyInfo{
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.pNext = nullptr,
		.dependencyFlags = 0,
		.memoryBarrierCount = 1,
		.pMemoryBarriers = &barrier,
		.bufferMemoryBarrierCount = 0,
		.pBufferMemoryBarriers = nullptr,
		.imageMemoryBarrierCount = 0,
		.pImageMemoryBarriers = nullptr
	};

	vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}

void VulkanAccelerationStructureCommands::BuildBlas(
	VkCommandBuffer commandBuffer,
	PFN_vkCmdBuildAccelerationStructuresKHR build,
	const RhiRayTracingGeometryDesc& geometry,
	VkDeviceAddress vertexBufferAddress,
	VkDeviceAddress indexBufferAddress,
	VkDeviceAddress scratchGpuAddress,
	VkAccelerationStructureKHR destination) noexcept
{
	const auto nativeGeometry = VulkanTypeConversions::BuildTriangleGeometry(geometry, vertexBufferAddress, indexBufferAddress);
	const auto buildInfo = VulkanTypeConversions::BuildAccelerationStructureInfo(
		nativeGeometry,
		VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
		ERhiTlasBuildMode::Build,
		destination,
		scratchGpuAddress);

	const std::uint32_t primitiveCount = geometry.IndexCount / 3u;
	const VkAccelerationStructureBuildRangeInfoKHR rangeInfo{.primitiveCount = primitiveCount, .primitiveOffset = 0, .firstVertex = 0, .transformOffset = 0};
	const VkAccelerationStructureBuildRangeInfoKHR* rangeInfos[] = {&rangeInfo};
	build(commandBuffer, 1, &buildInfo, rangeInfos);

	const VkMemoryBarrier2 buildBarrier{
		.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
		.pNext = nullptr,
		.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
		.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
		.dstStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
		.dstAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR
	};

	RecordMemoryBarrier(commandBuffer, buildBarrier);
}

void VulkanAccelerationStructureCommands::BuildTlas(
	VkCommandBuffer commandBuffer,
	PFN_vkCmdBuildAccelerationStructuresKHR build,
	VkDeviceAddress instanceDescsGpuAddress,
	std::uint32_t instanceCount,
	VkDeviceAddress scratchGpuAddress,
	VkAccelerationStructureKHR destination,
	ERhiTlasBuildMode buildMode) noexcept
{
	const auto geometry = VulkanTypeConversions::BuildInstanceGeometry(instanceDescsGpuAddress);
	const auto buildInfo = VulkanTypeConversions::BuildAccelerationStructureInfo(geometry, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, buildMode, destination, scratchGpuAddress);

	const VkAccelerationStructureBuildRangeInfoKHR rangeInfo{.primitiveCount = instanceCount, .primitiveOffset = 0, .firstVertex = 0, .transformOffset = 0};
	const VkAccelerationStructureBuildRangeInfoKHR* rangeInfos[] = {&rangeInfo};
	build(commandBuffer, 1, &buildInfo, rangeInfos);

	const VkMemoryBarrier2 buildBarrier{
		.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
		.pNext = nullptr,
		.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
		.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
		.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
		.dstAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR
	};

	RecordMemoryBarrier(commandBuffer, buildBarrier);
}
