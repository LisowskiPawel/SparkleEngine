#include "Vulkan/Device/VulkanDevice.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"

#include <format>

void VulkanDevice::SetObjectName(VkObjectType type, const void* handle, const std::string& name) const noexcept
{
	if (m_setDebugUtilsObjectName == nullptr || handle == nullptr || name.empty())
	{
		return;
	}
	const VkDebugUtilsObjectNameInfoEXT nameInfo{
		.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
		.objectType = type,
		.objectHandle = reinterpret_cast<std::uint64_t>(handle),
		.pObjectName = name.c_str()
	};
	(void) m_setDebugUtilsObjectName(m_device, &nameInfo);
}

void VulkanDevice::LoadDeviceDebugFunctions() noexcept
{
	if (!m_bDebugUtilsEnabled || m_device == VK_NULL_HANDLE)
	{
		return;
	}

	m_setDebugUtilsObjectName = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetDeviceProcAddr(m_device, "vkSetDebugUtilsObjectNameEXT"));
	m_debugEvents = VulkanDebugEventFunctions{
		.BeginLabel = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(vkGetDeviceProcAddr(m_device, "vkCmdBeginDebugUtilsLabelEXT")),
		.EndLabel = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(vkGetDeviceProcAddr(m_device, "vkCmdEndDebugUtilsLabelEXT")),
		.InsertLabel = reinterpret_cast<PFN_vkCmdInsertDebugUtilsLabelEXT>(vkGetDeviceProcAddr(m_device, "vkCmdInsertDebugUtilsLabelEXT"))
	};
}

void VulkanDevice::NameBootstrapObjects() noexcept
{
	SetObjectName(VK_OBJECT_TYPE_DEVICE, m_device, "Sparkle Vulkan Device");
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const VulkanCommandQueue& queue = *m_queues[queueIndex];
		const std::string queueName = std::format("Sparkle Vulkan {} Queue", RhiQueueTypeToString(static_cast<RhiQueueType>(queueIndex)));
		SetObjectName(VK_OBJECT_TYPE_QUEUE, queue.GetNativeQueue(), queueName);
		SetObjectName(VK_OBJECT_TYPE_SEMAPHORE, queue.GetTimelineSemaphore(), queueName + " Timeline");
	}
}

VulkanAdapterInfo VulkanDevice::BuildAdapterInfo(const VkPhysicalDeviceProperties& properties)
{
	const std::uint32_t version = properties.driverVersion;
	return VulkanAdapterInfo{
		.Name = properties.deviceName,
		.Driver = std::format("{}.{}.{} ({:#010x})", VK_API_VERSION_MAJOR(version), VK_API_VERSION_MINOR(version), VK_API_VERSION_PATCH(version), version),
		.VendorId = properties.vendorID,
		.DeviceId = properties.deviceID,
		.ApiVersion = properties.apiVersion
	};
}
