// The Vulkan instance, device and queues, with the validation messages and the interposer that wrap them.

#pragma once

#include "Device/GraphicsDevice.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "Vulkan/Diagnostics/VulkanDebugMessenger.h"
#include "Vulkan/Diagnostics/VulkanDebugEvents.h"
#include "Vulkan/Device/VulkanQueueTopology.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <deque>
#include <mutex>
#include <span>
#include <string>

struct VulkanRayTracingFeatureStatus final
{
	bool bEnabledAccelerationStructure = false;
	bool bEnabledInlineRayQuery = false;
	bool bEnabledRayTracingPipeline = false;
};

struct VulkanFeatureStatus final
{
	bool bEnabledMemoryBudget = false;
	bool bSupportsDynamicRendering = false;
	bool bEnabledSamplerAnisotropy = false;
	bool bSupportsFillModeNonSolid = false;
	bool bSupportsDualSourceBlending = false;
	bool bSupportsShaderInt64 = false;
	bool bEnabledShaderFloat64 = false;
	bool bEnabledHostQueryReset = false;
	bool bNonUniformSampledImagesEnabled = false;
	bool bEnabledPartiallyBoundDescriptorArrays = false;
	bool bSupportsShaderDemoteToHelperInvocation = false;
	bool bSupportsDescriptorIndexing = false;
	VulkanRayTracingFeatureStatus RayTracing;
};

struct VulkanRayTracingFunctions final
{
	PFN_vkGetBufferDeviceAddress GetBufferDeviceAddress = nullptr;
	PFN_vkCreateAccelerationStructureKHR CreateAccelerationStructure = nullptr;
	PFN_vkDestroyAccelerationStructureKHR DestroyAccelerationStructure = nullptr;
	PFN_vkGetAccelerationStructureBuildSizesKHR GetAccelerationStructureBuildSizes = nullptr;
	PFN_vkCmdBuildAccelerationStructuresKHR CmdBuildAccelerationStructures = nullptr;
	PFN_vkGetAccelerationStructureDeviceAddressKHR GetAccelerationStructureDeviceAddress = nullptr;
	PFN_vkCreateRayTracingPipelinesKHR CreateRayTracingPipelines = nullptr;
	PFN_vkGetRayTracingShaderGroupHandlesKHR GetRayTracingShaderGroupHandles = nullptr;
	PFN_vkCmdTraceRaysKHR CmdTraceRays = nullptr;
};

class VulkanCommandQueue;

class VulkanDevice final : public GraphicsDevice
{
public:
	explicit VulkanDevice(const RhiInterposerHooks& interposerHooks) noexcept;
	~VulkanDevice() noexcept override;

	PFN_vkQueuePresentKHR GetQueuePresent() const noexcept { return m_queuePresent; }

	VkInstance GetInstance() const noexcept { return m_instance; }

	VkPhysicalDevice GetPhysicalDevice() const noexcept { return m_physicalDevice; }

	VkDevice GetNativeDevice() const noexcept { return m_device; }

	// Layouts keep the returned address, so samplers live at a stable address until the device goes.
	const VkSampler& GetImmutableSampler(const RhiSamplerDesc& desc) noexcept;

	VulkanCommandQueue& GetCommandQueue(RhiQueueType queueType) const noexcept;
	std::uint32_t GetQueueFamilyIndex(RhiQueueType queueType) const noexcept;
	bool HasIndependentQueue(RhiQueueType queueType) const noexcept;

	// Resources stay visible to every admitted queue family without ownership transfers.
	std::span<const std::uint32_t> GetResourceQueueFamilies() const noexcept
	{
		auto resourceQueueFamilies = m_queueTopology.GetFamilyIndices();
		return resourceQueueFamilies;
	}

	void SetObjectName(VkObjectType type, const void* handle, const std::string& name) const noexcept;

	const VulkanDebugEventFunctions& GetDebugEventFunctions() const noexcept { return m_debugEvents; }

	const VulkanFeatureStatus& GetFeatureStatus() const noexcept { return m_featureStatus; }

	const VulkanRayTracingFunctions& GetRayTracingFunctions() const noexcept { return m_rayTracingFunctions; }

private:
	struct ImmutableSampler final
	{
		RhiSamplerDesc Desc;
		VkSampler Sampler = VK_NULL_HANDLE;
	};

	void CreateInstance() noexcept;
	void SelectPhysicalDevice() noexcept;
	void CreateLogicalDevice() noexcept;
	void CreateCommandQueues() noexcept;

	void NotifyInterposerDeviceCreated() noexcept;
	RhiVulkanExtensionRequirements GetInterposerExtensionRequirements() const noexcept;

	void LoadDeviceDebugFunctions() noexcept;
	void LoadRayTracingFunctions() noexcept;
	void BuildRayTracingCapabilities() noexcept;
	void NameBootstrapObjects() noexcept;

	VkInstance m_instance = VK_NULL_HANDLE;
	VulkanDebugMessenger m_debugMessenger;
	VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
	VkDevice m_device = VK_NULL_HANDLE;
	std::mutex m_immutableSamplerMutex;
	std::deque<ImmutableSampler> m_immutableSamplers;
	VulkanQueueTopology m_queueTopology;
	PFN_vkSetDebugUtilsObjectNameEXT m_setDebugUtilsObjectName = nullptr;
	VulkanDebugEventFunctions m_debugEvents;
	VulkanFeatureStatus m_featureStatus;
	VulkanRayTracingFunctions m_rayTracingFunctions;
	PFN_vkQueuePresentKHR m_queuePresent = vkQueuePresentKHR;
	bool m_bDebugUtilsEnabled = false;
};
