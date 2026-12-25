#pragma once

#include "Vulkan/VulkanIncludes.h"

#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"
#include "RHI/Public/RayTracing/RhiRayTracingDesc.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "Vulkan/Diagnostics/VulkanDebugMessenger.h"
#include "Vulkan/Diagnostics/VulkanDebugEvents.h"
#include "Vulkan/Device/VulkanQueueTopology.h"
#include "Vulkan/Device/VulkanRayTracingFeatureQuery.h"

#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <span>
#include <string>

struct VulkanAdapterInfo final
{
	std::string Name;
	std::string Driver;
	std::uint32_t VendorId = 0;
	std::uint32_t DeviceId = 0;
	std::uint32_t ApiVersion = 0;
	std::array<std::uint8_t, VK_LUID_SIZE> Luid = {};
	bool bLuidValid = false;
};

struct VulkanFeatureStatus final
{
	bool bEnabledMemoryBudget = false;
	bool bSupportsDynamicRendering = false;
	bool bEnabledSamplerAnisotropy = false;
	bool bSupportsFillModeNonSolid = false;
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

class VulkanDevice final
{
public:
	explicit VulkanDevice(RhiInterposerHooks interposerHooks) noexcept;
	~VulkanDevice() noexcept;

	VulkanDevice(const VulkanDevice&) = delete;
	VulkanDevice& operator=(const VulkanDevice&) = delete;
	VulkanDevice(VulkanDevice&&) = delete;
	VulkanDevice& operator=(VulkanDevice&&) = delete;

	void WaitForIdle() noexcept;
	PFN_vkQueuePresentKHR GetQueuePresent() const noexcept { return m_queuePresent; }
	void NotifyInterposerPresentationReady(bool bReady) noexcept;
	void ShutdownInterposer() noexcept;

	VkInstance GetInstance() const noexcept { return m_instance; }

	VkPhysicalDevice GetPhysicalDevice() const noexcept { return m_physicalDevice; }

	VkDevice GetNativeDevice() const noexcept { return m_device; }

	// Layouts keep the returned address, so samplers live at a stable address until the device goes.
	const VkSampler& GetImmutableSampler(const RhiSamplerDesc& desc) noexcept;

	VkQueue GetQueue(RhiQueueType queueType) const noexcept;
	VulkanCommandQueue& GetCommandQueue(RhiQueueType queueType) noexcept;
	const VulkanCommandQueue& GetCommandQueue(RhiQueueType queueType) const noexcept;
	std::uint32_t GetQueueFamilyIndex(RhiQueueType queueType) const noexcept;
	bool HasIndependentQueue(RhiQueueType queueType) const noexcept;

	// Resources stay visible to every admitted queue family without ownership transfers.
	std::span<const std::uint32_t> GetResourceQueueFamilies() const noexcept { return m_queueTopology.GetFamilyIndices(); }

	void SetObjectName(VkObjectType type, const void* handle, const std::string& name) const noexcept;

	const VulkanDebugEventFunctions& GetDebugEventFunctions() const noexcept { return m_debugEvents; }

	const VulkanAdapterInfo& GetAdapterInfo() const noexcept { return m_adapterInfo; }

	const VulkanFeatureStatus& GetFeatureStatus() const noexcept { return m_featureStatus; }

	RhiRayTracingCapabilities GetRayTracingCapabilities() const noexcept;
	const VulkanRayTracingFunctions& GetRayTracingFunctions() const noexcept;

private:
	struct ImmutableSampler final
	{
		RhiSamplerDesc Desc;
		VkSampler Sampler = VK_NULL_HANDLE;
	};

	void CreateInstance() noexcept;
	void CreateDebugMessenger() noexcept;
	void SelectPhysicalDevice() noexcept;
	void CreateLogicalDevice() noexcept;
	void CreateCommandQueues() noexcept;
	void NotifyInterposerDeviceCreated() noexcept;
	RhiVulkanExtensionRequirements GetInterposerExtensionRequirements() const noexcept;
	void LoadDeviceDebugFunctions() noexcept;
	void LoadRayTracingFunctions() noexcept;
	void BuildRayTracingCapabilities() noexcept;
	void NameBootstrapObjects() noexcept;

	static bool IsLayerAvailable(const char* layerName) noexcept;
	static bool IsInstanceExtensionAvailable(const char* extensionName) noexcept;
	static VulkanAdapterInfo BuildAdapterInfo(const VkPhysicalDeviceProperties& properties);

	VkInstance m_instance = VK_NULL_HANDLE;
	VulkanDebugMessenger m_debugMessenger;
	VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
	VkDevice m_device = VK_NULL_HANDLE;
	std::mutex m_immutableSamplerMutex;
	std::deque<ImmutableSampler> m_immutableSamplers;
	std::array<std::unique_ptr<VulkanCommandQueue>, RhiQueueTypeCount> m_queues{};
	VulkanQueueTopology m_queueTopology;
	PFN_vkSetDebugUtilsObjectNameEXT m_setDebugUtilsObjectName = nullptr;
	VulkanDebugEventFunctions m_debugEvents;
	VulkanAdapterInfo m_adapterInfo;
	VulkanFeatureStatus m_featureStatus;
	RhiRayTracingCapabilities m_rayTracingCapabilities;
	VulkanRayTracingFunctions m_rayTracingFunctions;
	RhiInterposerHooks m_interposerHooks = {};
	PFN_vkQueuePresentKHR m_queuePresent = vkQueuePresentKHR;
	bool m_bDebugUtilsEnabled = false;
	bool m_bInterposerActive = false;
};
