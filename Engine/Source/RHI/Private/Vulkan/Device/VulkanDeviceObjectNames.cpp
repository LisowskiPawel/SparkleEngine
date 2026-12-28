// Names Vulkan objects for validation messages and captures, and loads the functions that do it.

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
		.pObjectName = name.c_str()};
	m_setDebugUtilsObjectName(m_device, &nameInfo);
}

void VulkanDevice::LoadDeviceDebugFunctions() noexcept
{
	if (!m_bDebugUtilsEnabled)
	{
		return;
	}

	m_setDebugUtilsObjectName = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetDeviceProcAddr(m_device, "vkSetDebugUtilsObjectNameEXT"));
	m_debugEvents = VulkanDebugEventFunctions{
		.BeginLabel = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(vkGetDeviceProcAddr(m_device, "vkCmdBeginDebugUtilsLabelEXT")),
		.EndLabel = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(vkGetDeviceProcAddr(m_device, "vkCmdEndDebugUtilsLabelEXT")),
		.InsertLabel = reinterpret_cast<PFN_vkCmdInsertDebugUtilsLabelEXT>(vkGetDeviceProcAddr(m_device, "vkCmdInsertDebugUtilsLabelEXT"))};
}

void VulkanDevice::NameBootstrapObjects() noexcept
{
	SetObjectName(VK_OBJECT_TYPE_DEVICE, m_device, "Sparkle Vulkan Device");
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto queueType = static_cast<RhiQueueType>(queueIndex);
		const VulkanCommandQueue& queue = GetCommandQueue(queueType);
		const std::string queueName = std::format("Sparkle Vulkan {} Queue", RhiQueueTypeToString(queueType));
		SetObjectName(VK_OBJECT_TYPE_QUEUE, queue.GetNativeQueue(), queueName);
		SetObjectName(VK_OBJECT_TYPE_SEMAPHORE, queue.GetTimelineSemaphore(), queueName + " Timeline");
	}
}
