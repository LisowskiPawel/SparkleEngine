#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Device/VulkanRhi.h"

RhiRayTracingCapabilities VulkanRhi::GetRayTracingCapabilities() const noexcept
{
	return m_rayTracingCapabilities;
}

const VulkanRayTracingFunctions& VulkanRhi::GetRayTracingFunctions() const noexcept
{
	return m_rayTracingFunctions;
}

void VulkanRhi::LoadRayTracingFunctions() noexcept
{
	if (m_device == VK_NULL_HANDLE || !m_featureStatus.RayTracing.bEnabledAccelerationStructure)
	{
		return;
	}

	auto& functions = m_rayTracingFunctions;
	functions.GetBufferDeviceAddress = reinterpret_cast<PFN_vkGetBufferDeviceAddress>(vkGetDeviceProcAddr(m_device, "vkGetBufferDeviceAddress"));
	functions.CreateAccelerationStructure = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(vkGetDeviceProcAddr(m_device, "vkCreateAccelerationStructureKHR"));
	functions.DestroyAccelerationStructure = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(vkGetDeviceProcAddr(m_device, "vkDestroyAccelerationStructureKHR"));
	functions.GetAccelerationStructureBuildSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(vkGetDeviceProcAddr(m_device, "vkGetAccelerationStructureBuildSizesKHR"));
	functions.CmdBuildAccelerationStructures = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(vkGetDeviceProcAddr(m_device, "vkCmdBuildAccelerationStructuresKHR"));
	functions.GetAccelerationStructureDeviceAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(vkGetDeviceProcAddr(m_device, "vkGetAccelerationStructureDeviceAddressKHR"));
	if (m_featureStatus.RayTracing.bEnabledRayTracingPipeline)
	{
		functions.CreateRayTracingPipelines = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(vkGetDeviceProcAddr(m_device, "vkCreateRayTracingPipelinesKHR"));
		functions.GetRayTracingShaderGroupHandles = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(vkGetDeviceProcAddr(m_device, "vkGetRayTracingShaderGroupHandlesKHR"));
		functions.CmdTraceRays = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(vkGetDeviceProcAddr(m_device, "vkCmdTraceRaysKHR"));
	}

	const bool bLoadedBufferAndStructure = functions.GetBufferDeviceAddress != nullptr && functions.CreateAccelerationStructure != nullptr;
	const bool bDestroyFunctionLoaded = bLoadedBufferAndStructure && (functions.DestroyAccelerationStructure != nullptr);
	const bool bLoadedBuild = functions.GetAccelerationStructureBuildSizes != nullptr && functions.CmdBuildAccelerationStructures != nullptr;
	const bool bLoaded = bDestroyFunctionLoaded && bLoadedBuild && functions.GetAccelerationStructureDeviceAddress != nullptr;

	if (!bLoaded)
	{
		m_featureStatus.RayTracing.bEnabledAccelerationStructure = false;
		m_featureStatus.RayTracing.bEnabledInlineRayQuery = false;
		m_featureStatus.RayTracing.bEnabledRayTracingPipeline = false;
	}
	if (functions.CreateRayTracingPipelines == nullptr || functions.GetRayTracingShaderGroupHandles == nullptr || functions.CmdTraceRays == nullptr)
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

	const bool bPipelineReadyHandleSize = m_featureStatus.RayTracing.bEnabledRayTracingPipeline && pipelineProperties.shaderGroupHandleSize != 0;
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
