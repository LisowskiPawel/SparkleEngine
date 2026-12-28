// Creates the three Vulkan queues of the device and gives access to them.

#include "Vulkan/Device/VulkanDevice.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRhiLogger, "RHI.Vulkan");

VulkanCommandQueue& VulkanDevice::GetCommandQueue(RhiQueueType queueType) const noexcept
{
	auto& commandQueue = static_cast<VulkanCommandQueue&>(*m_queues[RhiQueueTypeToIndex(queueType)]);
	return commandQueue;
}

std::uint32_t VulkanDevice::GetQueueFamilyIndex(RhiQueueType queueType) const noexcept
{
	const std::uint32_t queueFamilyIndex = m_queueTopology.Get(queueType).FamilyIndex;
	return queueFamilyIndex;
}

bool VulkanDevice::HasIndependentQueue(RhiQueueType queueType) const noexcept
{
	const bool bIndependentQueue = m_queueTopology.HasIndependentQueue(queueType);
	return bIndependentQueue;
}

void VulkanDevice::CreateCommandQueues() noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto queueType = static_cast<RhiQueueType>(queueIndex);
		const VulkanQueueLocation& location = m_queueTopology.Get(queueType);
		VkQueue nativeQueue = VK_NULL_HANDLE;
		vkGetDeviceQueue(m_device, location.FamilyIndex, location.QueueIndex, &nativeQueue);

		const bool bMissingNativeQueue = nativeQueue == VK_NULL_HANDLE;
		if (bMissingNativeQueue)
		{
			Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, "vkGetDeviceQueue returned a null queue for an admitted Vulkan queue family.");
		}

		m_queues[queueIndex] = std::make_unique<VulkanCommandQueue>(*this, queueType, nativeQueue);
	}
}
