#pragma once

#include "Commands/FrameCommandRecordingSlots.h"
#include "Core/Public/Threading/ThreadOwnership.h"
#include "Vulkan/VulkanIncludes.h"

#include <cstdint>
#include <memory>
#include <span>
#include <thread>

class VulkanDescriptorService;
class VulkanGpuMemoryAllocator;
class VulkanRecordingDescriptorPool;
class VulkanRecordingUploadPage;
class VulkanRenderCommandList;
class VulkanRhi;

class VulkanCommandRecordingContext final
{
public:
	VulkanCommandRecordingContext(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator, VulkanDescriptorService& descriptorService, std::uint32_t maximumFramesInFlight) noexcept;
	~VulkanCommandRecordingContext() noexcept;

	VulkanCommandRecordingContext(const VulkanCommandRecordingContext&) = delete;
	VulkanCommandRecordingContext& operator=(const VulkanCommandRecordingContext&) = delete;
	VulkanCommandRecordingContext(VulkanCommandRecordingContext&&) = delete;
	VulkanCommandRecordingContext& operator=(VulkanCommandRecordingContext&&) = delete;

	void BeginFrame(std::uint32_t frameIndex) noexcept;
	RhiCommandRecordingLease Acquire(ERhiQueueType queueType, std::uint32_t frameIndex, RhiCommandRecordingOwner owner) noexcept;
	RhiSubmissionToken SubmitBatch(
		ERhiQueueType queueType,
		std::span<RhiCommandRecordingLease> leases,
		std::span<const RhiSubmissionToken> waitTokens = {},
		VkSemaphore binaryWaitSemaphore = VK_NULL_HANDLE,
		VkPipelineStageFlags binaryWaitStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
		VkSemaphore binarySignalSemaphore = VK_NULL_HANDLE) noexcept;

private:
	using SlotState = CommandRecordingSlot::Status;

	struct CommandSlot final : CommandRecordingSlot
	{
		VulkanCommandRecordingContext* Owner = nullptr;
		VkCommandPool CommandPool = VK_NULL_HANDLE;
		VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
		std::unique_ptr<VulkanRenderCommandList> CommandList;
		std::unique_ptr<VulkanRecordingDescriptorPool> DescriptorPool;
		std::unique_ptr<VulkanRecordingUploadPage> UploadPage;
		std::thread::id RecordingThread;
		bool bRequiresPoolReset = false;
	};

	using SlotRing = FrameCommandRecordingSlots<CommandSlot>;
	void InitializeSlot(CommandSlot& slot);
	void CreateCommandPool(CommandSlot& slot);
	void AllocateCommandBuffer(CommandSlot& slot);
	void InitializeRecordingResources(CommandSlot& slot);
	void NameSlotObjects(const CommandSlot& slot) const noexcept;
	void ResetSlot(CommandSlot& slot) noexcept;
	void ResetCommandPool(CommandSlot& slot) noexcept;
	void BeginSlot(CommandSlot& slot) noexcept;
	void CloseSlot(CommandSlot& slot) noexcept;
	void ReleaseSlot(CommandSlot& slot) noexcept;
	void DestroySlots() noexcept;

	static void BeginLease(void* state) noexcept;
	static void CloseLease(void* state) noexcept;
	static void ReleaseLease(void* state) noexcept;
	[[noreturn]] void FailExhausted(ERhiQueueType queueType, std::uint32_t frameIndex) noexcept;
	[[noreturn]] static void FailOwnershipViolation(const CommandSlot& slot, const char* operation) noexcept;

	Threading::OwnerThread m_owner{"Vulkan command recording coordinator"};
	VulkanRhi* m_rhi = nullptr;
	VulkanGpuMemoryAllocator* m_memoryAllocator = nullptr;
	VulkanDescriptorService* m_descriptorService = nullptr;
	SlotRing m_slots;
};
