// Creates the Vulkan command pools and buffers that the command recording context reuses.

#include "Vulkan/Commands/VulkanCommandRecordingContext.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"

#include <algorithm>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanCommandRecordingLogger, "RHI.Vulkan.Commands");

static std::uint64_t QueryConstantBufferAlignment(const VulkanDevice& device) noexcept
{
	VkPhysicalDeviceProperties properties{};
	const auto physicalDevice = device.GetPhysicalDevice();
	vkGetPhysicalDeviceProperties(physicalDevice, &properties);

	const std::uint64_t queryConstantBufferAlignment = std::max<std::uint64_t>(properties.limits.minUniformBufferOffsetAlignment, 1);
	return queryConstantBufferAlignment;
}

class VulkanCommandRecordingSlot final : public CommandRecordingSlot
{
public:
	VulkanCommandRecordingSlot(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, const VulkanDescriptorAllocator& descriptorAllocator, std::size_t ordinal) :
		CommandRecordingSlot(ordinal, memoryAllocator, QueryConstantBufferAlignment(device)),
		m_device(device),
		m_descriptorPool(device)
	{
		const auto queueType = GetQueueType();

		const VkCommandPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
			.queueFamilyIndex = device.GetQueueFamilyIndex(queueType)};

		const auto nativeDevice = device.GetNativeDevice();
		const VkResult result = vkCreateCommandPool(nativeDevice, &poolInfo, nullptr, &m_commandPool);
		VulkanResult::RequireSuccess(result, "vkCreateCommandPool", g_vulkanCommandRecordingLogger);

		const VkCommandBufferAllocateInfo allocateInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = m_commandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1};

		const VkResult allocateCommandBuffersResult = vkAllocateCommandBuffers(nativeDevice, &allocateInfo, &m_commandBuffer);
		VulkanResult::RequireSuccess(allocateCommandBuffersResult, "vkAllocateCommandBuffers", g_vulkanCommandRecordingLogger);

		m_commandList = std::make_unique<VulkanCommandList>(queueType, memoryAllocator, m_uploads, device, descriptorAllocator, m_descriptorPool, m_commandBuffer);
		const std::string commandPoolName = MakeDebugName("Command Pool");
		const std::string commandBufferName = MakeDebugName("Command Buffer");
		const std::string descriptorPoolName = MakeDebugName("Recording Descriptor Pool");
		device.SetObjectName(VK_OBJECT_TYPE_COMMAND_POOL, m_commandPool, commandPoolName);
		device.SetObjectName(VK_OBJECT_TYPE_COMMAND_BUFFER, m_commandBuffer, commandBufferName);

		const auto nativePool = m_descriptorPool.GetNativePool();
		device.SetObjectName(VK_OBJECT_TYPE_DESCRIPTOR_POOL, nativePool, descriptorPoolName);
	}

	~VulkanCommandRecordingSlot() noexcept override
	{
		m_commandList.reset();
		const auto nativeDevice = m_device.GetNativeDevice();
		vkDestroyCommandPool(nativeDevice, m_commandPool, nullptr);
	}

private:
	void BeginNative() noexcept override
	{
		const VkCommandBufferBeginInfo beginInfo{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
		const VkResult result = vkBeginCommandBuffer(m_commandBuffer, &beginInfo);
		VulkanResult::RequireSuccess(result, "vkBeginCommandBuffer", g_vulkanCommandRecordingLogger);
	}

	void CloseNative() noexcept override
	{
		m_commandList->EndRasterPass();
		const VkResult result = vkEndCommandBuffer(m_commandBuffer);
		VulkanResult::RequireSuccess(result, "vkEndCommandBuffer", g_vulkanCommandRecordingLogger);
	}

	void ResetNative() noexcept override
	{
		m_descriptorPool.Reset();
		const auto nativeDevice = m_device.GetNativeDevice();
		const VkResult result = vkResetCommandPool(nativeDevice, m_commandPool, 0);
		VulkanResult::RequireSuccess(result, "vkResetCommandPool", g_vulkanCommandRecordingLogger);
	}

	VulkanDevice& m_device;
	VulkanRecordingDescriptorPool m_descriptorPool;
	VkCommandPool m_commandPool = VK_NULL_HANDLE;
	VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
};

VulkanCommandRecordingContext::VulkanCommandRecordingContext(
	VulkanDevice& device,
	VulkanGpuMemoryAllocator& memoryAllocator,
	const VulkanDescriptorAllocator& descriptorAllocator,
	std::uint32_t maximumFramesInFlight) noexcept :
	CommandRecordingContext(device.GetCommandQueues(), maximumFramesInFlight)
{
	for (std::size_t ordinal = 0; ordinal < maximumFramesInFlight * SlotsPerFrame; ++ordinal)
	{
		auto recordingSlot = std::make_unique<VulkanCommandRecordingSlot>(device, memoryAllocator, descriptorAllocator, ordinal);
		m_slots.push_back(std::move(recordingSlot));
	}
}
