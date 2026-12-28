// Records Vulkan acceleration-structure builds and ray dispatches.

#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Commands/VulkanBarriers.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"
#include "Vulkan/Device/VulkanDevice.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanCommandListLogger, "RHI.Vulkan.CommandList");

void VulkanCommandList::RecordRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept
{
	const auto& nativePipeline = static_cast<const VulkanRayTracingPipeline&>(pipeline);
	m_rayTracingBindings.PipelineLayout = nativePipeline.GetPipelineLayout();

	const auto pipelineHandle = nativePipeline.GetPipeline();
	vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipelineHandle);
}

void VulkanCommandList::RecordBlasBuild(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept
{
	const VkDeviceAddress vertices = ResolveBufferAddress(geometry.VertexBuffer.Resource, geometry.VertexBuffer.OffsetInBytes);
	const VkDeviceAddress indices = ResolveBufferAddress(geometry.IndexBuffer.Resource, geometry.IndexBuffer.OffsetInBytes);
	const auto nativeGeometry = VulkanTypeConversions::BuildTriangleGeometry(geometry, vertices, indices);
	BuildAccelerationStructure(nativeGeometry, geometry.IndexCount / 3u, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, RhiTlasBuildMode::Build, scratch, destination);
}

void VulkanCommandList::RecordTlasBuild(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode) noexcept
{
	const VkDeviceAddress instanceAddress = ResolveBufferAddress(instances);
	const auto geometry = VulkanTypeConversions::BuildInstanceGeometry(instanceAddress);
	BuildAccelerationStructure(geometry, instanceCount, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, buildMode, scratch, destination);
}

void VulkanCommandList::BuildAccelerationStructure(
	const VkAccelerationStructureGeometryKHR& geometry,
	std::uint32_t primitiveCount,
	VkAccelerationStructureTypeKHR type,
	RhiTlasBuildMode mode,
	RhiResourceHandle scratch,
	RhiResourceHandle destination) noexcept
{
	EndRasterPass();
	const VkDeviceAddress scratchAddress = ResolveBufferAddress(scratch);
	const VulkanRecordingResource result = RequireResource(destination);
	const bool bInvalidStructure = result.AccelerationStructure == VK_NULL_HANDLE || result.AccelerationStructureType != type;
	if (bInvalidStructure)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "Vulkan acceleration-structure destination does not match the requested level.");
	}

	const auto buildInfo = VulkanTypeConversions::BuildAccelerationStructureInfo(geometry, type, mode, result.AccelerationStructure, scratchAddress);
	const VkAccelerationStructureBuildRangeInfoKHR range{.primitiveCount = primitiveCount};
	const VkAccelerationStructureBuildRangeInfoKHR* const ranges[] = {&range};
	m_device.GetRayTracingFunctions().CmdBuildAccelerationStructures(m_commandBuffer, 1, &buildInfo, ranges);

	// Later builds read bottom levels. Shaders read either level.
	const VulkanResourceStateMapping written{.StageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
	const VulkanResourceStateMapping read{.StageMask = written.StageMask | GetShaderStages(), .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
	RecordVulkanMemoryBarrier(m_commandBuffer, written, read);
}

static VkStridedDeviceAddressRegionKHR ToNativeRegion(VkDeviceAddress table, const RhiRayTracingShaderTableRegion& region) noexcept
{
	VkStridedDeviceAddressRegionKHR nativeRegion = {.deviceAddress = region.SizeInBytes != 0 ? table + region.OffsetInBytes : 0, .stride = region.StrideInBytes, .size = region.SizeInBytes};
	return nativeRegion;
}

void VulkanCommandList::RecordTraceRays(const RhiTraceRaysDesc& desc) noexcept
{
	const VkDeviceAddress table = desc.ShaderTable->GetGpuAddress();
	const RhiRayTracingShaderTableRegions& regions = desc.ShaderTable->GetRegions();
	const VkStridedDeviceAddressRegionKHR rayGeneration = ToNativeRegion(table, regions.RayGeneration);
	const VkStridedDeviceAddressRegionKHR miss = ToNativeRegion(table, regions.Miss);
	const VkStridedDeviceAddressRegionKHR hitGroup = ToNativeRegion(table, regions.HitGroup);
	const VkStridedDeviceAddressRegionKHR callable{};

	FlushShaderDescriptorSets(VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, m_rayTracingBindings);
	m_device.GetRayTracingFunctions().CmdTraceRays(m_commandBuffer, &rayGeneration, &miss, &hitGroup, &callable, desc.Width, desc.Height, desc.Depth);
}

VkDeviceAddress VulkanCommandList::ResolveBufferAddress(RhiResourceHandle handle, std::uint64_t offsetInBytes) const noexcept
{
	const VulkanRecordingResource resource = RequireResource(handle);
	const bool bInvalidAddress = resource.BufferDeviceAddress == 0 || offsetInBytes >= resource.ResourceSizeInBytes;
	if (bInvalidAddress)
	{
		Diagnostics::Fatal(g_vulkanCommandListLogger, __FILE__, __LINE__, "A Vulkan command references a buffer range that has no GPU address.");
	}

	const auto bufferAddress = resource.BufferDeviceAddress + offsetInBytes;
	return bufferAddress;
}
