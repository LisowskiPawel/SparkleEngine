#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Commands/VulkanCommandRecordingContext.h"

#include "Commands/RhiCommandRecordingLeaseAccess.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Commands/VulkanRenderCommandList.h"
#include "Vulkan/Core/VulkanResult.h"
#include "Vulkan/Descriptors/VulkanDescriptorService.h"
#include "Vulkan/Descriptors/VulkanRecordingDescriptorPool.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Diagnostics/VulkanDebugNames.h"
#include "Vulkan/Memory/VulkanGpuMemoryAllocator.h"
#include "Vulkan/Resources/VulkanRecordingUploadPage.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <exception>
#include <format>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanCommandRecordingLogger, "RHI.Vulkan.Commands");

VulkanCommandRecordingContext::VulkanCommandRecordingContext(
	VulkanRhi& rhi,
	VulkanGpuMemoryAllocator& memoryAllocator,
	VulkanDescriptorService& descriptorService,
	std::uint32_t maximumFramesInFlight) noexcept :
	m_rhi(&rhi),
	m_memoryAllocator(&memoryAllocator),
	m_descriptorService(&descriptorService),
	m_slots(static_cast<std::size_t>(maximumFramesInFlight) * CommandSlotsPerFrame),
	m_frameRetirements(maximumFramesInFlight)
{
	for (std::size_t index = 0; index < m_slots.size(); ++index)
	{
		auto& slot = m_slots[index];
		slot.AssignIdentity(index);
		InitializeSlot(slot);
	}
}

VulkanCommandRecordingContext::~VulkanCommandRecordingContext() noexcept
{
	DestroySlots();
}

void VulkanCommandRecordingContext::BeginFrame(std::uint32_t frameIndex) noexcept
{
	m_owner.AssertAccess();
	const auto frameSlot = frameIndex % m_frameRetirements.size();
	auto& frame = m_frameRetirements[frameSlot];
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const auto queue = static_cast<ERhiQueueType>(queueIndex);
		const auto slots = std::span(m_slots).subspan(CommandSlotQueueOffset(frameSlot, queue), CommandSlotsPerFrameQueue);

		for (CommandSlot& slot : slots)
		{
			if (slot.State == SlotState::Recording || slot.State == SlotState::Closed)
			{
				FailOwnershipViolation(slot, "begin a frame while a recording lease remains active");
			}
		}

		const auto retirement = frame.GetToken(queue);
		if (retirement.IsValid())
		{
			m_rhi->GetCommandQueue(retirement.Queue).WaitForSubmission(retirement.Value);
		}
		for (CommandSlot& slot : slots)
		{
			if (slot.State != SlotState::Available)
			{
				ResetSlot(slot);
			}
		}
	}
	frame.Clear();
}

RhiCommandRecordingLease VulkanCommandRecordingContext::Acquire(ERhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept
{
	m_owner.AssertAccess();
	const auto frameSlot = frameIndex % m_frameRetirements.size();
	const auto slots = std::span(m_slots).subspan(CommandSlotQueueOffset(frameSlot, queueType), CommandSlotsPerFrameQueue);
	const auto available = std::ranges::find(slots, SlotState::Available, &CommandRecordingSlot::State);
	if (available == slots.end())
	{
		FailExhausted(queueType, frameIndex);
	}
	CommandSlot& slot = *available;
	slot.RecordingThread = {};
	slot.State = SlotState::Recording;
	slot.CommandList->SetRecordingOwner(owner);

	return RhiCommandRecordingLeaseAccess::CreateForSlot<&VulkanCommandRecordingContext::BeginSlot, &VulkanCommandRecordingContext::CloseSlot, &VulkanCommandRecordingContext::ReleaseSlot>(slot);
}

RhiSubmissionToken VulkanCommandRecordingContext::SubmitBatch(
	ERhiQueueType queueType,
	std::span<RhiCommandRecordingLease> leases,
	const RhiSubmissionState& waits,
	VkSemaphore binaryWaitSemaphore,
	VkSemaphore binarySignalSemaphore) noexcept
{
	m_owner.AssertAccess();
	std::array<CommandSlot*, CommandSlotsPerFrameQueue> slots{};
	std::array<VkCommandBufferSubmitInfo, CommandSlotsPerFrameQueue> commandBuffers{};

	for (std::size_t index = 0; index < leases.size(); ++index)
	{
		auto* const slot = static_cast<CommandSlot*>(RhiCommandRecordingLeaseAccess::CloseAndTakeSlot(leases[index]));
		assert(slot->State == SlotState::Closed);

		slots[index] = slot;
		commandBuffers[index] = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = slot->CommandBuffer};
	}

	const RhiSubmissionToken token = m_rhi->GetCommandQueue(queueType).Submit(
		VulkanQueueSubmission{
			.CommandBuffers = std::span<const VkCommandBufferSubmitInfo>(commandBuffers.data(), leases.size()),
			.Waits = waits,
			.BinaryWaitSemaphore = binaryWaitSemaphore,
			.BinarySignalSemaphore = binarySignalSemaphore
		});

	for (auto* slot : std::span(slots).first(leases.size()))
	{
		slot->CompleteSubmission(*slot->CommandList, token, m_frameRetirements[slot->FrameSlot]);
	}
	return token;
}

void VulkanCommandRecordingContext::InitializeSlot(CommandSlot& slot)
{
	slot.Owner = this;

	CreateCommandPool(slot);
	AllocateCommandBuffer(slot);
	InitializeRecordingResources(slot);
	NameSlotObjects(slot);
}

void VulkanCommandRecordingContext::CreateCommandPool(CommandSlot& slot)
{
	const VkCommandPoolCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
		.pNext = nullptr,
		.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
		.queueFamilyIndex = m_rhi->GetQueueFamilyIndex(slot.QueueType)
	};

	const VkResult result = vkCreateCommandPool(m_rhi->GetDevice(), &createInfo, nullptr, &slot.CommandPool);
	VulkanResult::RequireSuccess(result, "vkCreateCommandPool", g_vulkanCommandRecordingLogger);
}

void VulkanCommandRecordingContext::AllocateCommandBuffer(CommandSlot& slot)
{
	const VkCommandBufferAllocateInfo allocateInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.pNext = nullptr,
		.commandPool = slot.CommandPool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1
	};

	const VkResult result = vkAllocateCommandBuffers(m_rhi->GetDevice(), &allocateInfo, &slot.CommandBuffer);
	VulkanResult::RequireSuccess(result, "vkAllocateCommandBuffers", g_vulkanCommandRecordingLogger);
}

void VulkanCommandRecordingContext::InitializeRecordingResources(CommandSlot& slot)
{
	slot.DescriptorPool = std::make_unique<VulkanRecordingDescriptorPool>(*m_rhi);
	slot.UploadPage = std::make_unique<VulkanRecordingUploadPage>(*m_rhi, *m_memoryAllocator, CommandRecordingUploadPageBytes);

	slot.CommandList = std::make_unique<VulkanRenderCommandList>();
	slot.CommandList->SetRhi(m_rhi);
	slot.CommandList->SetMemoryAllocator(m_memoryAllocator);
	slot.CommandList->SetDescriptorService(m_descriptorService);
	slot.CommandList->SetDescriptorAllocator(&m_descriptorService->m_allocator);
	slot.CommandList->SetRecordingDescriptorPool(slot.DescriptorPool.get());
	slot.CommandList->SetRecordingUploadPage(slot.UploadPage.get());
	slot.CommandList->SetQueueType(slot.QueueType);
	slot.CommandList->SetNativeCommandBuffer(slot.CommandBuffer, m_rhi->GetDebugEventFunctions());
}

void VulkanCommandRecordingContext::NameSlotObjects(const CommandSlot& slot) const noexcept
{
	PFN_vkSetDebugUtilsObjectNameEXT setObjectName = m_rhi->GetSetDebugUtilsObjectName();
	if (setObjectName == nullptr)
	{
		return;
	}

	const std::string poolName = std::format("Sparkle Vulkan {} Command Pool Frame {} Context {}", RhiQueueTypeToString(slot.QueueType), slot.FrameSlot, slot.ContextIndex);
	(void) VulkanDebugNames::SetObjectName(setObjectName, m_rhi->GetDevice(), VK_OBJECT_TYPE_COMMAND_POOL, reinterpret_cast<std::uint64_t>(slot.CommandPool), poolName);

	const std::string commandBufferName = std::format("Sparkle Vulkan {} Command Buffer Frame {} Context {}", RhiQueueTypeToString(slot.QueueType), slot.FrameSlot, slot.ContextIndex);
	(void) VulkanDebugNames::SetObjectName(setObjectName, m_rhi->GetDevice(), VK_OBJECT_TYPE_COMMAND_BUFFER, reinterpret_cast<std::uint64_t>(slot.CommandBuffer), commandBufferName);

	const std::string descriptorPoolName = std::format("Sparkle Vulkan {} Recording Descriptor Pool Frame {} Context {}", RhiQueueTypeToString(slot.QueueType), slot.FrameSlot, slot.ContextIndex);
	(void)
		VulkanDebugNames::SetObjectName(setObjectName, m_rhi->GetDevice(), VK_OBJECT_TYPE_DESCRIPTOR_POOL, reinterpret_cast<std::uint64_t>(slot.DescriptorPool->GetNativePool()), descriptorPoolName);
}

void VulkanCommandRecordingContext::ResetSlot(CommandSlot& slot) noexcept
{
	assert(slot.State == SlotState::Submitted || slot.State == SlotState::Discarded);

	slot.DescriptorPool->Reset();
	slot.UploadPage->Reset();
	slot.CommandList->ResetTrackedResources();
	slot.CommandList->ResetBoundState();
	slot.CommandList->SetRecording(false);
	slot.CommandList->SetRecordingOwner(RhiCommandRecordingOwner::Coordinator);
	slot.RecordingThread = {};
	slot.State = SlotState::Available;
	slot.bRequiresPoolReset = true;
}

void VulkanCommandRecordingContext::ResetCommandPool(CommandSlot& slot) noexcept
{
	if (!slot.bRequiresPoolReset)
	{
		return;
	}

	const VkResult result = vkResetCommandPool(m_rhi->GetDevice(), slot.CommandPool, 0);
	VulkanResult::RequireSuccess(result, "vkResetCommandPool", g_vulkanCommandRecordingLogger);

	slot.bRequiresPoolReset = false;
}

void VulkanCommandRecordingContext::BeginSlot(CommandSlot& slot) noexcept
{
	if (slot.State != SlotState::Recording)
	{
		FailOwnershipViolation(slot, "begin a command buffer outside its recording lease");
	}

	const std::thread::id thread = std::this_thread::get_id();
	if (slot.RecordingThread == thread)
	{
		return;
	}
	if (slot.RecordingThread != std::thread::id{})
	{
		FailOwnershipViolation(slot, "record a command buffer from a second thread");
	}

	ResetCommandPool(slot);

	const VkCommandBufferBeginInfo beginInfo{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .pNext = nullptr, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, .pInheritanceInfo = nullptr};
	const VkResult result = vkBeginCommandBuffer(slot.CommandBuffer, &beginInfo);
	VulkanResult::RequireSuccess(result, "vkBeginCommandBuffer", g_vulkanCommandRecordingLogger);

	slot.RecordingThread = thread;
	slot.CommandList->SetRecording(true);
}

void VulkanCommandRecordingContext::CloseSlot(CommandSlot& slot) noexcept
{
	if (slot.State != SlotState::Recording)
	{
		FailOwnershipViolation(slot, "close a command buffer outside its recording lease");
	}

	BeginSlot(slot);
	if (slot.RecordingThread != std::this_thread::get_id())
	{
		FailOwnershipViolation(slot, "close a command buffer from a second thread");
	}

	slot.CommandList->CloseOpenRendering();
	const VkResult result = vkEndCommandBuffer(slot.CommandBuffer);
	VulkanResult::RequireSuccess(result, "vkEndCommandBuffer", g_vulkanCommandRecordingLogger);

	slot.CommandList->SetRecording(false);
	slot.State = SlotState::Closed;
}

void VulkanCommandRecordingContext::ReleaseSlot(CommandSlot& slot) noexcept
{
	if (slot.State == SlotState::Recording)
	{
		if (slot.RecordingThread != std::thread::id{} && slot.RecordingThread != std::this_thread::get_id())
		{
			FailOwnershipViolation(slot, "release a recording lease from a second thread");
		}

		slot.CommandList->SetRecording(false);
		slot.State = SlotState::Discarded;
	}
	else if (slot.State == SlotState::Closed)
	{
		slot.State = SlotState::Discarded;
	}
	else if (slot.State != SlotState::Available)
	{
		FailOwnershipViolation(slot, "release a recording lease after submission");
	}
}

void VulkanCommandRecordingContext::DestroySlots() noexcept
{
	m_owner.AssertAccess();
	for (std::size_t frameSlot = 0; frameSlot < m_frameRetirements.size(); ++frameSlot)
	{
		for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
		{
			const auto queue = static_cast<ERhiQueueType>(queueIndex);
			const auto retirement = m_frameRetirements[frameSlot].GetToken(queue);
			if (retirement.IsValid())
			{
				m_rhi->GetCommandQueue(retirement.Queue).WaitForSubmission(retirement.Value);
			}
			const auto slots = std::span(m_slots).subspan(CommandSlotQueueOffset(frameSlot, queue), CommandSlotsPerFrameQueue);
			for (CommandSlot& slot : slots)
			{
				slot.CommandList.reset();
				slot.UploadPage.reset();
				slot.DescriptorPool.reset();

				if (slot.CommandPool != VK_NULL_HANDLE)
				{
					vkDestroyCommandPool(m_rhi->GetDevice(), slot.CommandPool, nullptr);
					slot.CommandPool = VK_NULL_HANDLE;
					slot.CommandBuffer = VK_NULL_HANDLE;
				}
			}
		}
	}
}

[[noreturn]] void VulkanCommandRecordingContext::FailExhausted(ERhiQueueType queueType, std::uint32_t frameIndex) noexcept
{
	SPDLOG_LOGGER_CRITICAL(
		g_vulkanCommandRecordingLogger,
		"Vulkan {} recording contexts exhausted for frame slot {}.",
		RhiQueueTypeToString(queueType),
		frameIndex % m_frameRetirements.size());

	std::terminate();
}

[[noreturn]] void VulkanCommandRecordingContext::FailOwnershipViolation(const CommandSlot& slot, const char* operation) noexcept
{
	SPDLOG_LOGGER_CRITICAL(
		g_vulkanCommandRecordingLogger,
		"Vulkan {} command context {} for frame slot {} cannot {}.",
		RhiQueueTypeToString(slot.QueueType),
		slot.ContextIndex,
		slot.FrameSlot,
		operation != nullptr ? operation : "perform the requested operation");

	std::terminate();
}
