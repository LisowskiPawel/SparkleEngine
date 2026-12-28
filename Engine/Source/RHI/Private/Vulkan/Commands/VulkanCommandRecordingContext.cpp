// Creates the Vulkan command pools and buffers that the command recording context reuses.

#include "Vulkan/Commands/VulkanCommandRecordingContext.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include <algorithm>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanCommandRecordingLogger, "RHI.Vulkan.Commands");

static std::uint64_t QueryConstantBufferAlignment(const VulkanDevice& device) noexcept
{
	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(device.GetPhysicalDevice(), &properties);
	return std::max<std::uint64_t>(properties.limits.minUniformBufferOffsetAlignment, 1);
}

class VulkanCommandRecordingSlot final : public CommandRecordingSlot
{
public:
	VulkanCommandRecordingSlot(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const VulkanDescriptorService& descriptorService, std::size_t ordinal) :
		CommandRecordingSlot(ordinal, memoryAllocator, QueryConstantBufferAlignment(device)),
		m_device(device),
		m_descriptorPool(device)
	{
		const VkCommandPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
			.queueFamilyIndex = device.GetQueueFamilyIndex(GetQueueType())};
		VulkanResult::RequireSuccess(vkCreateCommandPool(device.GetNativeDevice(), &poolInfo, nullptr, &m_commandPool), "vkCreateCommandPool", g_vulkanCommandRecordingLogger);

		const VkCommandBufferAllocateInfo allocateInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = m_commandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1};
		VulkanResult::RequireSuccess(vkAllocateCommandBuffers(device.GetNativeDevice(), &allocateInfo, &m_commandBuffer), "vkAllocateCommandBuffers", g_vulkanCommandRecordingLogger);

		m_commandList = std::make_unique<VulkanCommandList>(GetQueueType(), memoryAllocator, m_uploads, device, descriptorService, m_descriptorPool, m_commandBuffer);
		const std::string commandPoolName = MakeDebugName("Command Pool");
		const std::string commandBufferName = MakeDebugName("Command Buffer");
		const std::string descriptorPoolName = MakeDebugName("Recording Descriptor Pool");
		device.SetObjectName(VK_OBJECT_TYPE_COMMAND_POOL, m_commandPool, commandPoolName);
		device.SetObjectName(VK_OBJECT_TYPE_COMMAND_BUFFER, m_commandBuffer, commandBufferName);
		device.SetObjectName(VK_OBJECT_TYPE_DESCRIPTOR_POOL, m_descriptorPool.GetNativePool(), descriptorPoolName);
	}

	~VulkanCommandRecordingSlot() noexcept override
	{
		m_commandList.reset();
		vkDestroyCommandPool(m_device.GetNativeDevice(), m_commandPool, nullptr);
	}

private:
	void BeginNative() noexcept override
	{
		const VkCommandBufferBeginInfo beginInfo{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
		VulkanResult::RequireSuccess(vkBeginCommandBuffer(m_commandBuffer, &beginInfo), "vkBeginCommandBuffer", g_vulkanCommandRecordingLogger);
	}

	void CloseNative() noexcept override
	{
		m_commandList->EndRasterPass();
		VulkanResult::RequireSuccess(vkEndCommandBuffer(m_commandBuffer), "vkEndCommandBuffer", g_vulkanCommandRecordingLogger);
	}

	void ResetNative() noexcept override
	{
		m_descriptorPool.Reset();
		VulkanResult::RequireSuccess(vkResetCommandPool(m_device.GetNativeDevice(), m_commandPool, 0), "vkResetCommandPool", g_vulkanCommandRecordingLogger);
	}

	VulkanDevice& m_device;
	VulkanRecordingDescriptorPool m_descriptorPool;
	VkCommandPool m_commandPool = VK_NULL_HANDLE;
	VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
};

VulkanCommandRecordingContext::VulkanCommandRecordingContext(
	VulkanDevice& device,
	VulkanGpuMemoryAllocator& memoryAllocator,
	const VulkanDescriptorService& descriptorService,
	std::uint32_t maximumFramesInFlight) noexcept :
	CommandRecordingContext(device.GetCommandQueues(), maximumFramesInFlight)
{
	for (std::size_t ordinal = 0; ordinal < maximumFramesInFlight * SlotsPerFrame; ++ordinal)
	{
		m_slots.push_back(std::make_unique<VulkanCommandRecordingSlot>(device, memoryAllocator, descriptorService, ordinal));
	}
}
