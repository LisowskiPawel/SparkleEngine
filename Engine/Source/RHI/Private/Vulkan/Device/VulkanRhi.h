#pragma once

#include "Vulkan/VulkanIncludes.h"

#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/RayTracing/RhiRayTracingDesc.h"
#include "Vulkan/Diagnostics/VulkanDebugLayer.h"
#include "Vulkan/Diagnostics/VulkanDebugEvents.h"
#include "Vulkan/Device/VulkanQueueTopology.h"
#include "Vulkan/Device/VulkanRayTracingFeatureQuery.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>

struct VulkanAdapterInfo final
{
	std::string Name;
	std::string Driver;
	std::uint32_t VendorId = 0;
	std::uint32_t DeviceId = 0;
	std::uint32_t ApiVersion = 0;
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

class VulkanRhi final
{
public:
	VulkanRhi() noexcept;
	~VulkanRhi() noexcept;

	VulkanRhi(const VulkanRhi&) = delete;
	VulkanRhi& operator=(const VulkanRhi&) = delete;
	VulkanRhi(VulkanRhi&&) = delete;
	VulkanRhi& operator=(VulkanRhi&&) = delete;

	void WaitForIdle() noexcept;

	VkInstance GetInstance() const noexcept { return m_instance; }

	VkPhysicalDevice GetPhysicalDevice() const noexcept { return m_physicalDevice; }

	VkDevice GetDevice() const noexcept { return m_device; }

	const VkSampler& GetImmutableSampler() const noexcept { return m_immutableSampler; }

	VkQueue GetQueue(ERhiQueueType queueType) const noexcept;
	VulkanCommandQueue& GetCommandQueue(ERhiQueueType queueType) noexcept;
	const VulkanCommandQueue& GetCommandQueue(ERhiQueueType queueType) const noexcept;
	std::uint32_t GetQueueFamilyIndex(ERhiQueueType queueType) const noexcept;
	bool HasIndependentQueue(ERhiQueueType queueType) const noexcept;

	// Resources stay visible to every admitted queue family without ownership transfers.
	std::span<const std::uint32_t> GetResourceQueueFamilies() const noexcept { return m_queueTopology.GetFamilyIndices(); }

	void SetObjectName(VkObjectType type, const void* handle, const std::string& name) const noexcept;

	const VulkanDebugEventFunctions& GetDebugEventFunctions() const noexcept { return m_debugEvents; }

	const VulkanAdapterInfo& GetAdapterInfo() const noexcept { return m_adapterInfo; }

	const VulkanFeatureStatus& GetFeatureStatus() const noexcept { return m_featureStatus; }

	RhiRayTracingCapabilities GetRayTracingCapabilities() const noexcept;
	const VulkanRayTracingFunctions& GetRayTracingFunctions() const noexcept;

private:
	void CreateInstance() noexcept;
	void CreateDebugMessenger() noexcept;
	void SelectPhysicalDevice() noexcept;
	void CreateLogicalDevice() noexcept;
	void CreateCommandQueues() noexcept;
	void LoadDeviceDebugFunctions() noexcept;
	void LoadRayTracingFunctions() noexcept;
	void BuildRayTracingCapabilities() noexcept;
	void NameBootstrapObjects() noexcept;

	static bool IsLayerAvailable(const char* layerName) noexcept;
	static bool IsInstanceExtensionAvailable(const char* extensionName) noexcept;
	static VulkanAdapterInfo BuildAdapterInfo(const VkPhysicalDeviceProperties& properties);

	VkInstance m_instance = VK_NULL_HANDLE;
	VulkanDebugLayer m_debugLayer;
	VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
	VkDevice m_device = VK_NULL_HANDLE;
	VkSampler m_immutableSampler = VK_NULL_HANDLE;
	std::array<std::unique_ptr<VulkanCommandQueue>, RhiQueueTypeCount> m_queues{};
	VulkanQueueTopology m_queueTopology;
	PFN_vkSetDebugUtilsObjectNameEXT m_setDebugUtilsObjectName = nullptr;
	VulkanDebugEventFunctions m_debugEvents;
	VulkanAdapterInfo m_adapterInfo;
	VulkanFeatureStatus m_featureStatus;
	RhiRayTracingCapabilities m_rayTracingCapabilities;
	VulkanRayTracingFunctions m_rayTracingFunctions;
	bool m_bDebugUtilsEnabled = false;
};
