#include "Vulkan/VulkanPCH.h"
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#include "Vulkan/Device/VulkanDeviceExtensions.h"

#include <array>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogVulkanGpuCrash, "RHI.Vulkan.GpuCrash");

namespace VulkanGpuCrash
{
	PFN_vkCmdSetCheckpointNV SetCheckpoint = nullptr;
	PFN_vkGetQueueCheckpointDataNV GetCheckpoints = nullptr;
}

VulkanGpuCrashConfiguration::VulkanGpuCrashConfiguration(
	VkPhysicalDevice physicalDevice, std::span<const VkExtensionProperties> available, std::vector<const char*>& enabled)
{
	if (GpuCrashSession::Current() == nullptr)
	{
		return;
	}
	VkPhysicalDeviceProperties properties;
	vkGetPhysicalDeviceProperties(physicalDevice, &properties);
	if (properties.vendorID != 0x10de)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Aftermath requires an NVIDIA Vulkan device.");
	}

	const std::array required{VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME, VK_NV_DEVICE_DIAGNOSTICS_CONFIG_EXTENSION_NAME};
	for (const char* name : required)
	{
		if (!VulkanDeviceExtensions::Contains(available, name))
		{
			Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, name);
		}
		enabled.push_back(name);
	}

	VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &m_features};
	vkGetPhysicalDeviceFeatures2(physicalDevice, &features);
	if (m_features.diagnosticsConfig != VK_TRUE)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Vulkan diagnosticsConfig is unavailable.");
	}

	m_config.flags = VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_SHADER_DEBUG_INFO_BIT_NV | VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_RESOURCE_TRACKING_BIT_NV
	    | VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_SHADER_ERROR_REPORTING_BIT_NV;
}

void VulkanGpuCrashConfiguration::Attach(VkDeviceCreateInfo& device, VkPhysicalDeviceFeatures2& features) noexcept
{
	if (m_features.diagnosticsConfig == VK_TRUE)
	{
		m_features.pNext = features.pNext;
		features.pNext = &m_features;
		m_config.pNext = device.pNext;
		device.pNext = &m_config;
	}
}

void VulkanGpuCrash::Initialize(VkDevice device)
{
	if (GpuCrashSession::Current() == nullptr)
	{
		return;
	}

	SetCheckpoint = reinterpret_cast<PFN_vkCmdSetCheckpointNV>(vkGetDeviceProcAddr(device, "vkCmdSetCheckpointNV"));
	GetCheckpoints = reinterpret_cast<PFN_vkGetQueueCheckpointDataNV>(vkGetDeviceProcAddr(device, "vkGetQueueCheckpointDataNV"));
	if (!SupportsCheckpoints())
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Requested Vulkan checkpoint functions are unavailable.");
	}
}

bool VulkanGpuCrash::SupportsCheckpoints() noexcept
{
	return SetCheckpoint != nullptr && GetCheckpoints != nullptr;
}

void VulkanGpuCrash::Checkpoint(VkCommandBuffer commands, const void* token) noexcept
{
	if (SetCheckpoint != nullptr && commands != VK_NULL_HANDLE && token != nullptr)
	{
		SetCheckpoint(commands, token);
	}
}

void VulkanGpuCrash::ObserveLoss(VulkanRhi& rhi, ERhiQueueType observedQueue, VkResult result) noexcept
{
	auto* session = GpuCrashSession::Current();
	if (session == nullptr || result != VK_ERROR_DEVICE_LOST || !session->BeginLoss())
	{
		return;
	}

	CollectDeviceLossReport(rhi, observedQueue, GetCheckpoints, *session);
	session->Finish(result);
}
