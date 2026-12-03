#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Device/VulkanRhi.h"

RhiRayTracingCapabilities VulkanRhi::GetRayTracingCapabilities() const noexcept
{
	return m_rayTracingCapabilities;
}

PFN_vkGetBufferDeviceAddress VulkanRhi::GetGetBufferDeviceAddress() const noexcept
{
	return m_getBufferDeviceAddress;
}

PFN_vkCreateAccelerationStructureKHR VulkanRhi::GetCreateAccelerationStructure() const noexcept
{
	return m_createAccelerationStructure;
}

PFN_vkDestroyAccelerationStructureKHR VulkanRhi::GetDestroyAccelerationStructure() const noexcept
{
	return m_destroyAccelerationStructure;
}

PFN_vkGetAccelerationStructureBuildSizesKHR VulkanRhi::GetAccelerationStructureBuildSizes() const noexcept
{
	return m_getAccelerationStructureBuildSizes;
}

PFN_vkCmdBuildAccelerationStructuresKHR VulkanRhi::GetCmdBuildAccelerationStructures() const noexcept
{
	return m_cmdBuildAccelerationStructures;
}

PFN_vkGetAccelerationStructureDeviceAddressKHR VulkanRhi::GetAccelerationStructureDeviceAddress() const noexcept
{
	return m_getAccelerationStructureDeviceAddress;
}

PFN_vkCreateRayTracingPipelinesKHR VulkanRhi::GetCreateRayTracingPipelines() const noexcept
{
	return m_createRayTracingPipelines;
}

PFN_vkGetRayTracingShaderGroupHandlesKHR VulkanRhi::GetRayTracingShaderGroupHandles() const noexcept
{
	return m_getRayTracingShaderGroupHandles;
}

PFN_vkCmdTraceRaysKHR VulkanRhi::GetCmdTraceRays() const noexcept
{
	return m_cmdTraceRays;
}

void VulkanRhi::LoadRayTracingFunctions() noexcept
{
	if (m_device == VK_NULL_HANDLE || !m_featureStatus.RayTracing.bEnabledAccelerationStructure)
	{
		return;
	}

	m_getBufferDeviceAddress = reinterpret_cast<PFN_vkGetBufferDeviceAddress>(vkGetDeviceProcAddr(m_device, "vkGetBufferDeviceAddress"));
	if (m_getBufferDeviceAddress == nullptr)
	{
		m_getBufferDeviceAddress = reinterpret_cast<PFN_vkGetBufferDeviceAddress>(vkGetDeviceProcAddr(m_device, "vkGetBufferDeviceAddressKHR"));
	}
	m_createAccelerationStructure = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(vkGetDeviceProcAddr(m_device, "vkCreateAccelerationStructureKHR"));
	m_destroyAccelerationStructure = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(vkGetDeviceProcAddr(m_device, "vkDestroyAccelerationStructureKHR"));
	m_getAccelerationStructureBuildSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(vkGetDeviceProcAddr(m_device, "vkGetAccelerationStructureBuildSizesKHR"));
	m_cmdBuildAccelerationStructures = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(vkGetDeviceProcAddr(m_device, "vkCmdBuildAccelerationStructuresKHR"));
	m_getAccelerationStructureDeviceAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(vkGetDeviceProcAddr(m_device, "vkGetAccelerationStructureDeviceAddressKHR"));
	if (m_featureStatus.RayTracing.bEnabledRayTracingPipeline)
	{
		m_createRayTracingPipelines = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(vkGetDeviceProcAddr(m_device, "vkCreateRayTracingPipelinesKHR"));
		m_getRayTracingShaderGroupHandles = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(vkGetDeviceProcAddr(m_device, "vkGetRayTracingShaderGroupHandlesKHR"));
		m_cmdTraceRays = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(vkGetDeviceProcAddr(m_device, "vkCmdTraceRaysKHR"));
	}

	const bool bLoadedAccelerationStructure = m_getBufferDeviceAddress != nullptr && m_createAccelerationStructure != nullptr;
	const bool bDestroyFunctionLoaded = bLoadedAccelerationStructure && (m_destroyAccelerationStructure != nullptr);
	const bool bLoadedBuildSizes = bDestroyFunctionLoaded && (m_getAccelerationStructureBuildSizes != nullptr);
	const bool bLoadedAccelerationStructures = bLoadedBuildSizes && (m_cmdBuildAccelerationStructures != nullptr);
	const bool bLoaded = bLoadedAccelerationStructures && (m_getAccelerationStructureDeviceAddress != nullptr);

	if (!bLoaded)
	{
		m_featureStatus.RayTracing.bEnabledAccelerationStructure = false;
		m_featureStatus.RayTracing.bEnabledInlineRayQuery = false;
		m_featureStatus.RayTracing.bEnabledRayTracingPipeline = false;
	}
	if (m_createRayTracingPipelines == nullptr || m_getRayTracingShaderGroupHandles == nullptr || m_cmdTraceRays == nullptr)
	{
		m_featureStatus.RayTracing.bEnabledRayTracingPipeline = false;
	}
}

void VulkanRhi::BuildRayTracingCapabilities() noexcept
{
	m_rayTracingCapabilities = {};
	if (m_physicalDevice == VK_NULL_HANDLE || !m_featureStatus.RayTracing.bEnabledAccelerationStructure)
	{
		return;
	}

	VkPhysicalDeviceAccelerationStructurePropertiesKHR accelerationStructureProperties{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
	VkPhysicalDeviceRayTracingPipelinePropertiesKHR pipelineProperties{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
	VkPhysicalDeviceProperties2 properties{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
	properties.pNext = &accelerationStructureProperties;
	if (m_featureStatus.RayTracing.bEnabledRayTracingPipeline)
	{
		pipelineProperties.pNext = properties.pNext;
		properties.pNext = &pipelineProperties;
	}
	vkGetPhysicalDeviceProperties2(m_physicalDevice, &properties);

	const bool bPipelineReadyTracingPipelines = m_featureStatus.RayTracing.bEnabledRayTracingPipeline && m_createRayTracingPipelines != nullptr;
	const bool bPipelineReadyGroupHandles = bPipelineReadyTracingPipelines && (m_getRayTracingShaderGroupHandles != nullptr);
	const bool bPipelineReadyTraceRays = bPipelineReadyGroupHandles && (m_cmdTraceRays != nullptr);
	const bool bPipelineReadyHandleSize = bPipelineReadyTraceRays && (pipelineProperties.shaderGroupHandleSize != 0);
	const bool bPipelineReadyBaseAlignment = bPipelineReadyHandleSize && (pipelineProperties.shaderGroupBaseAlignment != 0);
	const bool bPipelineReadyHandleAlignment = bPipelineReadyBaseAlignment && (pipelineProperties.shaderGroupHandleAlignment != 0);
	const bool bPipelineReady = bPipelineReadyHandleAlignment && (pipelineProperties.maxShaderGroupStride != 0);

	m_rayTracingCapabilities = RhiRayTracingCapabilities{
	    .bSupportsAccelerationStructure = true,
	    .bSupportsInlineRayQuery = m_featureStatus.RayTracing.bEnabledInlineRayQuery,
	    .bSupportsRayTracingPipeline = bPipelineReady,
	    .MaxTraceRecursionDepth = bPipelineReady ? pipelineProperties.maxRayRecursionDepth : 0,
	    .MaxRayPayloadSizeInBytes = bPipelineReady ? kRhiRayTracingMaxPayloadSizeInBytes : 0u,
	    .MaxRayAttributeSizeInBytes = bPipelineReady ? pipelineProperties.maxRayHitAttributeSize : 0,
	    .ShaderGroupHandleSizeInBytes = bPipelineReady ? pipelineProperties.shaderGroupHandleSize : 0,
	    .ShaderTableAlignmentInBytes = bPipelineReady ? pipelineProperties.shaderGroupBaseAlignment : 0,
	    .ShaderTableRecordAlignmentInBytes = bPipelineReady ? pipelineProperties.shaderGroupHandleAlignment : 0,
	    .MaxShaderTableRecordStrideInBytes = bPipelineReady ? pipelineProperties.maxShaderGroupStride : 0,
	    .AccelerationStructureByteAlignment = 256,
	    .ScratchBufferByteAlignment = accelerationStructureProperties.minAccelerationStructureScratchOffsetAlignment};
}
