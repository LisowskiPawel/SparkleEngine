#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanRenderCommandList.h"
#include "Vulkan/Pipeline/VulkanRayTracingPipeline.h"
#include "Vulkan/RayTracing/VulkanRayTracingShaderTable.h"

#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/RayTracing/VulkanAccelerationStructureCommands.h"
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

void VulkanRenderCommandList::BuildBottomLevelAccelerationStructure(const RhiRayTracingGeometryDesc& geometry, RhiGpuVirtualAddress scratchGpuAddress, RhiGpuVirtualAddress resultGpuAddress) noexcept
{
	const VkDeviceAddress vertexBufferAddress = ResolveRayTracingBufferAddress(geometry.VertexBuffer);
	const VkDeviceAddress indexBufferAddress = ResolveRayTracingBufferAddress(geometry.IndexBuffer);
	const auto buildAccelerationStructures = m_rhi->GetRayTracingFunctions().CmdBuildAccelerationStructures;
	const bool bGeometryValid = RhiContract::IsRayTracingGeometryDescUsable(geometry);
	const bool bBuffersValid = vertexBufferAddress != 0 && indexBufferAddress != 0;
	const bool bOutputValid = scratchGpuAddress != 0 && resultGpuAddress != 0;

	if (buildAccelerationStructures == nullptr || !bGeometryValid || !bBuffersValid || !bOutputValid)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan BLAS build requires build support, valid geometry and GPU addresses.");
	}
	EndDynamicRenderingIfNeeded();

	TrackResource(geometry.VertexBuffer.Resource);
	TrackResource(geometry.IndexBuffer.Resource);

	VulkanRecordingResource resultResource;
	const bool bResultResolved = ResolveAddress(resultGpuAddress, resultResource);
	const bool bStructureMatchesStructure = bResultResolved && resultResource.AccelerationStructure != VK_NULL_HANDLE;
	const bool bAccelerationStructureMatches = bStructureMatchesStructure && (resultResource.AccelerationStructureType == VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR);

	if (!bAccelerationStructureMatches)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan BLAS destination does not resolve to a bottom-level acceleration structure.");
	}

	VulkanAccelerationStructureCommands::BuildBlas(
	    m_commandBuffer,
	    buildAccelerationStructures,
	    geometry,
	    vertexBufferAddress,
	    indexBufferAddress,
	    scratchGpuAddress,
	    resultResource.AccelerationStructure);
}

void VulkanRenderCommandList::BuildTlas(
    RhiGpuVirtualAddress instanceDescsGpuAddress,
    std::uint32_t instanceCount,
    RhiGpuVirtualAddress scratchGpuAddress,
    RhiGpuVirtualAddress resultGpuAddress,
    ERhiTlasBuildMode buildMode) noexcept
{
	const auto buildAccelerationStructures = m_rhi->GetRayTracingFunctions().CmdBuildAccelerationStructures;
	const bool bOutputValid = scratchGpuAddress != 0 && resultGpuAddress != 0;

	if (buildAccelerationStructures == nullptr || instanceDescsGpuAddress == 0 || !bOutputValid)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan TLAS build requires build support and valid GPU addresses.");
	}
	EndDynamicRenderingIfNeeded();

	VulkanRecordingResource resultResource;
	const bool bResultResolved = ResolveAddress(resultGpuAddress, resultResource);
	const bool bStructureMatchesStructure = bResultResolved && resultResource.AccelerationStructure != VK_NULL_HANDLE;
	const bool bAccelerationStructureMatches = bStructureMatchesStructure && (resultResource.AccelerationStructureType == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR);

	if (!bAccelerationStructureMatches)
	{
		Diagnostics::Fatal(g_vulkanRenderCommandListLogger, __FILE__, __LINE__, "Vulkan TLAS destination does not resolve to a TLAS.");
	}

	VulkanAccelerationStructureCommands::BuildTlas(
	    m_commandBuffer,
	    buildAccelerationStructures,
	    instanceDescsGpuAddress,
	    instanceCount,
	    scratchGpuAddress,
	    resultResource.AccelerationStructure,
	    buildMode);
}

void VulkanRenderCommandList::TraceRays(const TraceRaysDesc& desc) noexcept
{
	RhiContract::ValidateTraceRaysDesc(desc, m_queueType, m_boundRayTracingPipeline);
	const auto* table = dynamic_cast<const VulkanRayTracingShaderTable*>(desc.ShaderTable);
	const auto traceRays = m_rhi->GetRayTracingFunctions().CmdTraceRays;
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
	const VkStridedDeviceAddressRegionKHR callable = nativeRegion(regions.Callable);
	FlushRayTracingDescriptorSets();
	traceRays(m_commandBuffer, &rayGeneration, &miss, &hitGroup, &callable, desc.Width, desc.Height, desc.Depth);
}

VkDeviceAddress VulkanRenderCommandList::ResolveRayTracingBufferAddress(const RhiRayTracingBufferBinding& binding) const noexcept
{
	VulkanRecordingResource resource;
	const bool bResourceResolved = ResolveResource(binding.Resource, resource);
	const bool bBufferAvailable = bResourceResolved && resource.Buffer != VK_NULL_HANDLE;
	if (!bBufferAvailable || resource.BufferDeviceAddress == 0)
	{
		return 0;
	}

	return resource.BufferDeviceAddress + binding.OffsetInBytes;
}
