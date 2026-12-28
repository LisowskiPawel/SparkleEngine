// Loads the Vulkan ray-tracing functions and reads the limits of the device.

#include "Vulkan/Device/VulkanDevice.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRhiLogger, "RHI.Vulkan");

static PFN_vkVoidFunction RequireDeviceFunction(VkDevice device, const char* name) noexcept
{
	const PFN_vkVoidFunction function = vkGetDeviceProcAddr(device, name);
	const bool bMissingFunction = function == nullptr;
	if (bMissingFunction)
	{
		const auto failureMessage = std::format("The Vulkan device enabled ray tracing but does not provide {}.", name);
		Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, failureMessage);
	}

	return function;
}

void VulkanDevice::LoadRayTracingFunctions() noexcept
{
	if (!m_featureStatus.RayTracing.bEnabledAccelerationStructure)
	{
		return;
	}

	VulkanRayTracingFunctions& functions = m_rayTracingFunctions;
	functions.GetBufferDeviceAddress = reinterpret_cast<PFN_vkGetBufferDeviceAddress>(RequireDeviceFunction(m_device, "vkGetBufferDeviceAddress"));
	functions.CreateAccelerationStructure = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(RequireDeviceFunction(m_device, "vkCreateAccelerationStructureKHR"));
	functions.DestroyAccelerationStructure = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(RequireDeviceFunction(m_device, "vkDestroyAccelerationStructureKHR"));
	functions.GetAccelerationStructureBuildSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(RequireDeviceFunction(m_device, "vkGetAccelerationStructureBuildSizesKHR"));
	functions.CmdBuildAccelerationStructures = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(RequireDeviceFunction(m_device, "vkCmdBuildAccelerationStructuresKHR"));
	functions.GetAccelerationStructureDeviceAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(RequireDeviceFunction(m_device, "vkGetAccelerationStructureDeviceAddressKHR"));
	if (m_featureStatus.RayTracing.bEnabledRayTracingPipeline)
	{
		functions.CreateRayTracingPipelines = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(RequireDeviceFunction(m_device, "vkCreateRayTracingPipelinesKHR"));
		functions.GetRayTracingShaderGroupHandles = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(RequireDeviceFunction(m_device, "vkGetRayTracingShaderGroupHandlesKHR"));
		functions.CmdTraceRays = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(RequireDeviceFunction(m_device, "vkCmdTraceRaysKHR"));
	}
}

void VulkanDevice::BuildRayTracingCapabilities() noexcept
{
	if (!m_featureStatus.RayTracing.bEnabledAccelerationStructure)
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

	const bool bPipelineReady = m_featureStatus.RayTracing.bEnabledRayTracingPipeline;
	m_rayTracingCapabilities = RhiRayTracingCapabilities{
		.bSupportsAccelerationStructure = true,
		.bSupportsInlineRayQuery = m_featureStatus.RayTracing.bEnabledInlineRayQuery,
		.bSupportsRayTracingPipeline = bPipelineReady,
		.MaxTraceRecursionDepth = pipelineProperties.maxRayRecursionDepth,
		.MaxRayPayloadSizeInBytes = bPipelineReady ? kRhiRayTracingMaxPayloadSizeInBytes : 0u,
		.MaxRayAttributeSizeInBytes = pipelineProperties.maxRayHitAttributeSize,
		.ShaderGroupHandleSizeInBytes = pipelineProperties.shaderGroupHandleSize,
		.ShaderTableAlignmentInBytes = pipelineProperties.shaderGroupBaseAlignment,
		.ShaderTableRecordAlignmentInBytes = pipelineProperties.shaderGroupHandleAlignment,
		.MaxShaderTableRecordStrideInBytes = pipelineProperties.maxShaderGroupStride,
		.AccelerationStructureByteAlignment = 256,
		.ScratchBufferByteAlignment = accelerationStructureProperties.minAccelerationStructureScratchOffsetAlignment};
}
