#pragma once

#include "Core/Public/Threading/ThreadOwnership.h"
#include "RHI/Public/Memory/RhiMemoryTypes.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"
#include "Vulkan/Memory/VulkanRecordingResource.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string_view>
#include <vector>

class VulkanDevice;
struct VmaAllocator_T;

struct VulkanMemoryRequest final
{
	RhiMemoryResidencyClass ResidencyClass = RhiMemoryResidencyClass::DeviceLocal;
	// Set for a transient resource that aliases part of an existing block.
	VulkanGpuMemoryBlockRecord* MemoryBlock = nullptr;
	VkDeviceSize MemoryBlockOffset = 0;
	VkDeviceSize MinimumAlignment = 1;
	// A command slot owns its upload pages on the recording thread. Every other resource belongs to the coordinator.
	bool bRecordingSlotOwned = false;
};

class VulkanGpuMemoryAllocator final
{
public:
	explicit VulkanGpuMemoryAllocator(VulkanDevice& device) noexcept;
	~VulkanGpuMemoryAllocator() noexcept;

	VulkanGpuMemoryAllocator(const VulkanGpuMemoryAllocator&) = delete;
	VulkanGpuMemoryAllocator& operator=(const VulkanGpuMemoryAllocator&) = delete;
	VulkanGpuMemoryAllocator(VulkanGpuMemoryAllocator&&) = delete;
	VulkanGpuMemoryAllocator& operator=(VulkanGpuMemoryAllocator&&) = delete;

	void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept;

	VkMemoryRequirements GetMemoryRequirements(const VkImageCreateInfo& createInfo) const noexcept;
	VkMemoryRequirements GetMemoryRequirements(const VkBufferCreateInfo& createInfo) const noexcept;
	std::unique_ptr<VulkanGpuAllocationRecord> CreateBuffer(VkBufferCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept;
	std::unique_ptr<VulkanGpuAllocationRecord> CreateImage(VkImageCreateInfo createInfo, const VulkanMemoryRequest& request, std::wstring_view debugName) noexcept;
	std::unique_ptr<VulkanGpuMemoryBlockRecord> CreateTransientMemoryBlock(std::uint64_t sizeInBytes, std::uint64_t alignment, std::wstring_view debugName) noexcept;

	bool WriteAllocation(VulkanGpuAllocationRecord& record, const void* data, std::size_t sizeInBytes, std::size_t destinationOffsetInBytes = 0) noexcept;
	bool ReadAllocation(const VulkanGpuAllocationRecord& record, void* data, std::size_t sizeInBytes) noexcept;
	VulkanGpuAllocationRecord* FindAllocationRecord(RhiResourceHandle resource) const noexcept;

	void QueueDestroyResource(std::unique_ptr<VulkanGpuAllocationRecord> record) noexcept;
	void QueueDestroyMemoryBlock(std::unique_ptr<VulkanGpuMemoryBlockRecord> record) noexcept;
	void DrainCompletedReleases(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) noexcept;
	void FlushPendingReleases() noexcept;

	void PublishRecordingReadView() noexcept;
	// Workers see only the published view. The coordinator can also use resources created after publication.
	bool ResolveRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording, VulkanRecordingResource& outResource) const noexcept;
	RhiRecordingResourceLifetime* RetainRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept;

private:
	friend struct VulkanGpuAllocationRecord;
	struct RecordingReadView;

	void DestroyAllocation(VulkanGpuAllocationRecord& record) noexcept;
	bool EnsureBlockAllocated(VulkanGpuMemoryBlockRecord& memoryBlock, VkMemoryRequirements requirements) noexcept;
	std::unique_ptr<VulkanGpuAllocationRecord> RegisterResource(
		const VulkanRecordingResource& native,
		VmaAllocation_T* allocation,
		const VulkanMemoryRequest& request,
		std::wstring_view debugName) noexcept;

	VulkanDevice& m_device;
	Threading::OwnerThread m_owner{"Vulkan GPU memory allocator"};
	VmaAllocator_T* m_allocator = nullptr;
	mutable std::mutex m_recordsMutex;
	std::vector<VulkanGpuAllocationRecord*> m_liveRecords;
	// The coordinator owns both pending lists. Destruction may acquire the records mutex.
	std::vector<std::unique_ptr<VulkanGpuAllocationRecord>> m_pendingReleases;
	std::vector<std::unique_ptr<VulkanGpuMemoryBlockRecord>> m_pendingMemoryBlockReleases;
	std::atomic<std::shared_ptr<const RecordingReadView>> m_recordingResources;
};
