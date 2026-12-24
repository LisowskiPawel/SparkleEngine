#pragma once

#include "Vulkan/VulkanIncludes.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <span>
#include <vector>

class GpuCrashSession;
class VulkanRhi;

class VulkanGpuCrashConfiguration final
{
public:
	VulkanGpuCrashConfiguration(
		VkPhysicalDevice physicalDevice, std::span<const VkExtensionProperties> available, std::vector<const char*>& enabled);
	void Attach(VkDeviceCreateInfo& device, VkPhysicalDeviceFeatures2& features) noexcept;

private:
	VkPhysicalDeviceDiagnosticsConfigFeaturesNV m_features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DIAGNOSTICS_CONFIG_FEATURES_NV};
	VkDeviceDiagnosticsConfigCreateInfoNV m_config{VK_STRUCTURE_TYPE_DEVICE_DIAGNOSTICS_CONFIG_CREATE_INFO_NV};
};

namespace VulkanGpuCrash
{
	void Initialize(VkDevice device);
	bool SupportsCheckpoints() noexcept;
	void Checkpoint(VkCommandBuffer commands, const void* token) noexcept;
	void ObserveLoss(VulkanRhi& rhi, ERhiQueueType observedQueue, VkResult result) noexcept;
	void CollectDeviceLossReport(VulkanRhi& rhi, ERhiQueueType observedQueue, PFN_vkGetQueueCheckpointDataNV readCheckpoints, GpuCrashSession& session) noexcept;
}
