#include "Vulkan/Commands/VulkanCommandRecordingContext.h"

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Commands/VulkanCommandList.h"
#include "Vulkan/Diagnostics/VulkanResult.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Commands/VulkanRecordingUploadAllocator.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanCommandRecordingLogger, "RHI.Vulkan.Commands");

class VulkanCommandRecordingSlot final : public CommandRecordingSlot
{
public:
	VulkanCommandRecordingSlot(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator, VulkanDescriptorService& descriptorService, std::size_t ordinal) :
		CommandRecordingSlot(ordinal),
		m_device(device),
		m_descriptorPool(device),
		m_uploadPage(device, memoryAllocator, CommandRecordingUploadPageBytes)
	{
		const VkCommandPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
			.queueFamilyIndex = device.GetQueueFamilyIndex(GetQueueType())
		};
		VulkanResult::RequireSuccess(vkCreateCommandPool(device.GetNativeDevice(), &poolInfo, nullptr, &m_commandPool), "vkCreateCommandPool", g_vulkanCommandRecordingLogger);

		const VkCommandBufferAllocateInfo allocateInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = m_commandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1
		};
		VulkanResult::RequireSuccess(vkAllocateCommandBuffers(device.GetNativeDevice(), &allocateInfo, &m_commandBuffer), "vkAllocateCommandBuffers", g_vulkanCommandRecordingLogger);

		m_commandList = std::make_unique<VulkanCommandList>(
			device,
			memoryAllocator,
			descriptorService,
			descriptorService.GetDescriptorTables(),
			m_descriptorPool,
			m_uploadPage,
			m_commandBuffer,
			GetQueueType());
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

	VkCommandBuffer GetCommandBuffer() const noexcept { return m_commandBuffer; }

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
		m_uploadPage.Reset();
		VulkanResult::RequireSuccess(vkResetCommandPool(m_device.GetNativeDevice(), m_commandPool, 0), "vkResetCommandPool", g_vulkanCommandRecordingLogger);
	}

	VulkanDevice& m_device;
	VulkanRecordingDescriptorPool m_descriptorPool;
	VulkanRecordingUploadAllocator m_uploadPage;
	VkCommandPool m_commandPool = VK_NULL_HANDLE;
	VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
};

VulkanCommandRecordingContext::VulkanCommandRecordingContext(
	VulkanDevice& device,
	VulkanGpuMemoryAllocator& memoryAllocator,
	VulkanDescriptorService& descriptorService,
	std::uint32_t maximumFramesInFlight) noexcept :
	CommandRecordingContext(maximumFramesInFlight),
	m_device(device)
{
	for (std::size_t ordinal = 0; ordinal < maximumFramesInFlight * SlotsPerFrame; ++ordinal)
	{
		m_slots.push_back(std::make_unique<VulkanCommandRecordingSlot>(device, memoryAllocator, descriptorService, ordinal));
	}
}

VulkanCommandRecordingContext::~VulkanCommandRecordingContext() noexcept
{
	DestroySlots();
}

void VulkanCommandRecordingContext::WaitForSubmission(RhiSubmissionToken token) noexcept
{
	m_device.GetCommandQueue(token.Queue).WaitForSubmission(token.Value);
}

RhiSubmissionToken VulkanCommandRecordingContext::SubmitBatch(
	RhiQueueType queueType,
	std::span<RhiCommandRecordingLease> leases,
	const RhiSubmissionState& waits,
	VkSemaphore binaryWaitSemaphore,
	VkSemaphore binarySignalSemaphore) noexcept
{
	const SlotBatch slots = CloseBatch(leases);
	std::array<VkCommandBufferSubmitInfo, SlotsPerFrameQueue> commandBuffers{};
	for (std::size_t index = 0; index < leases.size(); ++index)
	{
		commandBuffers[index] = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = static_cast<const VulkanCommandRecordingSlot*>(slots[index])->GetCommandBuffer()};
	}

	const RhiSubmissionToken token = m_device.GetCommandQueue(queueType).Submit(
		VulkanQueueSubmission{
			.CommandBuffers = std::span(commandBuffers).first(leases.size()),
			.Waits = waits,
			.BinaryWaitSemaphore = binaryWaitSemaphore,
			.BinarySignalSemaphore = binarySignalSemaphore
		});
	CompleteBatch(std::span(slots).first(leases.size()), token);
	return token;
}
