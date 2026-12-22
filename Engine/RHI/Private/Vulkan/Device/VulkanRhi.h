#pragma once

#include "Vulkan/VulkanIncludes.h"

#include "Commands/RhiQueue.h"
#include "Diagnostics/RhiDiagnostics.h"
#include "RayTracing/RhiRayTracingDesc.h"
#include "Vulkan/Diagnostics/VulkanDebugLayer.h"
#include "Vulkan/Diagnostics/VulkanDebugEvents.h"
#include "Vulkan/Device/VulkanQueueTopology.h"
#include "Vulkan/Device/VulkanRayTracingFeatureQuery.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct VulkanAdapterInfo final
{
	std::string Name;
	std::string Driver;
	std::string Vendor;
	std::uint32_t VendorId = 0;
	std::uint32_t DeviceId = 0;
	std::uint32_t ApiVersion = 0;
	std::uint32_t DriverVersion = 0;
	VkPhysicalDeviceType DeviceType = VK_PHYSICAL_DEVICE_TYPE_OTHER;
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

	VkInstance GetInstance() const noexcept;
	VkPhysicalDevice GetPhysicalDevice() const noexcept;
	VkDevice GetDevice() const noexcept;
	const VkSampler& GetImmutableSampler() const noexcept { return m_immutableSampler; }
	VkQueue GetGraphicsQueue() const noexcept;
	VkQueue GetQueue(ERhiQueueType queueType) const noexcept;
	VulkanCommandQueue& GetCommandQueue(ERhiQueueType queueType) noexcept;
	const VulkanCommandQueue& GetCommandQueue(ERhiQueueType queueType) const noexcept;
	std::uint32_t GetGraphicsQueueFamilyIndex() const noexcept;
	std::uint32_t GetQueueFamilyIndex(ERhiQueueType queueType) const noexcept;
	bool HasIndependentQueue(ERhiQueueType queueType) const noexcept;
	void ConfigureResourceQueueSharing(VkBufferCreateInfo& createInfo) const noexcept;
	void ConfigureResourceQueueSharing(VkImageCreateInfo& createInfo) const noexcept;
	void ConfigureResourceQueueSharing(VkSwapchainCreateInfoKHR& createInfo) const noexcept;
	PFN_vkSetDebugUtilsObjectNameEXT GetSetDebugUtilsObjectName() const noexcept;
	const VulkanDebugEventFunctions& GetDebugEventFunctions() const noexcept;
	const VulkanAdapterInfo& GetAdapterInfo() const noexcept;
	const VulkanFeatureStatus& GetFeatureStatus() const noexcept;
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
	static std::string FormatApiVersion(std::uint32_t version);
	static std::string FormatDriverVersion(const VkPhysicalDeviceProperties& properties);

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
