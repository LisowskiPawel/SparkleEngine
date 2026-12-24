#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanRenderCommandList.h"
#include "Vulkan/Commands/VulkanBarriers.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"
#include "Vulkan/RayTracing/VulkanRayTracingShaderTable.h"
#include "Vulkan/Device/VulkanRhi.h"

#include "Core/Public/Diagnostics/Verify.h"

#include "Validation/RhiContract.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRenderCommandListLogger, "RHI.Vulkan.CommandList");

void VulkanRenderCommandList::SetRayTracingPipeline(const RayTracingPipeline& pipeline) noexcept
{
	const auto* nativePipeline = dynamic_cast<const VulkanRayTracingPipeline*>(&pipeline);
	if (nativePipeline == nullptr)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan ray-tracing pipeline binding received a foreign pipeline.");
	}

	m_rayTracingBindings.PipelineLayout = nativePipeline->GetPipelineLayout();
	vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, nativePipeline->GetPipeline());
	m_boundRayTracingPipeline = &pipeline;
}

void VulkanRenderCommandList::BuildBottomLevelAccelerationStructure(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept
{
	const VkDeviceAddress vertices = ResolveBufferAddress(geometry.VertexBuffer.Resource, geometry.VertexBuffer.OffsetInBytes);
	const VkDeviceAddress indices = ResolveBufferAddress(geometry.IndexBuffer.Resource, geometry.IndexBuffer.OffsetInBytes);
	const bool bBuffersValid = vertices != 0 && indices != 0;
	if (!bBuffersValid || !RhiContract::IsRayTracingGeometryDescUsable(geometry))
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan BLAS build requires valid geometry and GPU addresses.");
	}

	TrackResource(geometry.VertexBuffer.Resource);
	TrackResource(geometry.IndexBuffer.Resource);
	const auto nativeGeometry = VulkanTypeConversions::BuildTriangleGeometry(geometry, vertices, indices);
	BuildAccelerationStructure(nativeGeometry, geometry.IndexCount / 3u, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, ERhiTlasBuildMode::Build, scratch, destination);
}

void VulkanRenderCommandList::BuildTlas(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, ERhiTlasBuildMode buildMode) noexcept
{
	const VkDeviceAddress instanceAddress = ResolveBufferAddress(instances);
	if (instanceAddress == 0)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan TLAS build requires a valid instance-buffer address.");
	}

	TrackResource(instances);
	const auto geometry = VulkanTypeConversions::BuildInstanceGeometry(instanceAddress);
	BuildAccelerationStructure(geometry, instanceCount, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, buildMode, scratch, destination);
}

void VulkanRenderCommandList::BuildAccelerationStructure(
	const VkAccelerationStructureGeometryKHR& geometry,
	std::uint32_t primitiveCount,
	VkAccelerationStructureTypeKHR type,
	ERhiTlasBuildMode mode,
	RhiResourceHandle scratch,
	RhiResourceHandle destination) noexcept
{
	const auto build = m_rhi.GetRayTracingFunctions().CmdBuildAccelerationStructures;
	const VkDeviceAddress scratchAddress = ResolveBufferAddress(scratch);
	if (build == nullptr || scratchAddress == 0)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan acceleration-structure build requires build support and a scratch address.");
	}

	VulkanRecordingResource result;
	const bool bResolved = ResolveResource(destination, result) && result.AccelerationStructure != VK_NULL_HANDLE;
	if (!bResolved || result.AccelerationStructureType != type)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan acceleration-structure destination does not match the requested level.");
	}

	EndRasterPass();
	TrackResource(scratch);
	TrackResource(destination);

	const auto buildInfo = VulkanTypeConversions::BuildAccelerationStructureInfo(geometry, type, mode, result.AccelerationStructure, scratchAddress);
	const VkAccelerationStructureBuildRangeInfoKHR range{.primitiveCount = primitiveCount};
	const VkAccelerationStructureBuildRangeInfoKHR* const ranges[] = {&range};
	build(m_commandBuffer, 1, &buildInfo, ranges);

	// Later builds read bottom levels. Shaders read either level.
	const VulkanResourceStateMapping written{.StageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
	const VulkanResourceStateMapping read{.StageMask = written.StageMask | GetShaderStages(), .AccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
	RecordVulkanMemoryBarrier(m_commandBuffer, written, read);
}

void VulkanRenderCommandList::TraceRays(const TraceRaysDesc& desc) noexcept
{
	RhiContract::ValidateTraceRaysDesc(desc, m_queueType, m_boundRayTracingPipeline);
	const auto* table = dynamic_cast<const VulkanRayTracingShaderTable*>(desc.ShaderTable);
	const auto traceRays = m_rhi.GetRayTracingFunctions().CmdTraceRays;
	if (traceRays == nullptr || table == nullptr)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan TraceRays requires a loaded function and a native shader table.");
	}

	TrackResource(table->GetResource());
	const VkDeviceAddress baseAddress = table->GetDeviceAddress();
	const auto nativeRegion = [baseAddress](const RhiRayTracingShaderTableRegion& region)
	{
		return VkStridedDeviceAddressRegionKHR{.deviceAddress = region.SizeInBytes != 0 ? baseAddress + region.OffsetInBytes : 0, .stride = region.StrideInBytes, .size = region.SizeInBytes};
	};
	const RhiRayTracingShaderTableRegions& regions = table->GetRegions();
	const VkStridedDeviceAddressRegionKHR rayGeneration = nativeRegion(regions.RayGeneration);
	const VkStridedDeviceAddressRegionKHR miss = nativeRegion(regions.Miss);
	const VkStridedDeviceAddressRegionKHR hitGroup = nativeRegion(regions.HitGroup);
	const VkStridedDeviceAddressRegionKHR callable{};

	FlushShaderDescriptorSets(VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, m_rayTracingBindings);
	traceRays(m_commandBuffer, &rayGeneration, &miss, &hitGroup, &callable, desc.Width, desc.Height, desc.Depth);
}

VkDeviceAddress VulkanRenderCommandList::ResolveBufferAddress(RhiResourceHandle handle, std::uint64_t offsetInBytes) const noexcept
{
	VulkanRecordingResource resource;
	const bool bAddressable = ResolveResource(handle, resource) && resource.BufferDeviceAddress != 0;
	return bAddressable && offsetInBytes < resource.ResourceSizeInBytes ? resource.BufferDeviceAddress + offsetInBytes : 0;
}
