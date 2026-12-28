// What every backend's GPU memory allocator shares: its live allocations and their destruction once the GPU has finished with them.

#pragma once

#include "Core/Public/Threading/ThreadOwnership.h"
#include "Commands/CommandQueue.h"
#include "Memory/RhiRecordingResourceLifetime.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <array>
#include <cstddef>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <source_location>
#include <span>
#include <string_view>
#include <vector>

class GpuMemoryAllocator;

// One buffer or texture with the memory behind it.
struct GpuAllocationRecord
{
	virtual ~GpuAllocationRecord() noexcept;

	// The command slot retains its upload pages through its queue token, so recordings never look them up.
	bool IsExposed() const noexcept
	{
		const bool bExposed = !bRecordingSlotOwned && !bPendingRelease;
		return bExposed;
	}

	// The native object that clients name the resource by.
	RhiResourceHandle Handle;
	GpuMemoryAllocator* Owner = nullptr;

	// The bytes of a host buffer, which stays mapped for its whole lifetime; empty for every other resource.
	std::span<std::byte> CpuMemory;
	bool bPendingRelease = false;
	bool bRecordingSlotOwned = false;
	RhiRecordingResourceLifetime RecordingLifetime;
};

// The host-visible buffers that the engine itself needs beside the ones its clients describe.
enum class GpuHostBufferKind : std::uint8_t
{
	// Copy source of an upload.
	Staging,
	// Copy destination that the CPU reads.
	Readback,
	// Constant data of one command list; owned by the command slot on the recording thread, never by the coordinator.
	RecordingUpload,
	ShaderTable,
};

// An owned handle carries the neutral record pointer, so every backend converts through these two.
inline RhiOwnedResourceHandle ToOwnedResourceHandle(std::unique_ptr<GpuAllocationRecord> record) noexcept
{
	RhiOwnedResourceHandle ownedResourceHandle = {record.release()};
	return ownedResourceHandle;
}

inline GpuAllocationRecord* GetGpuAllocationRecord(RhiOwnedResourceHandle handle) noexcept
{
	auto gpuAllocationRecord = static_cast<GpuAllocationRecord*>(handle.Value);
	return gpuAllocationRecord;
}

class GpuMemoryAllocator
{
public:
	virtual ~GpuMemoryAllocator() noexcept;

	GpuMemoryAllocator(const GpuMemoryAllocator&) = delete;
	GpuMemoryAllocator& operator=(const GpuMemoryAllocator&) = delete;

	// Lets the native allocator spread its housekeeping over frames.
	virtual void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept = 0;

	// Null when the memory cannot be had.
	virtual std::unique_ptr<GpuAllocationRecord> CreateHostBuffer(GpuHostBufferKind kind, std::uint64_t sizeInBytes, std::wstring_view debugName) noexcept = 0;
	virtual RhiGpuVirtualAddress GetBufferAddress(const GpuAllocationRecord& buffer) const noexcept = 0;

	// False when the range lies outside the buffer's mapped memory.
	bool WriteBuffer(const GpuAllocationRecord& buffer, std::uint64_t offsetInBytes, std::span<const std::byte> bytes) noexcept;

	// What the GPU wrote into a readback buffer; empty when it cannot be read. The GPU must have finished writing.
	std::span<const std::byte> ReadBuffer(const GpuAllocationRecord& buffer) noexcept;

	// The record is destroyed once no recording refers to it and the GPU has finished every submission that used it.
	void QueueDestroyResource(std::unique_ptr<GpuAllocationRecord> record) noexcept;
	void DrainCompletedReleases() noexcept;

	// For an idle GPU with no recording in flight: drops the snapshot and destroys every unreferenced release.
	void FlushPendingReleases() noexcept;

	// Gives recording threads the resources that exist now.
	void RefreshRecordingSnapshot() noexcept;

	// Workers see only the snapshot. The coordinator can also retain resources created after it.
	RhiRecordingResourceLifetime* RetainRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept;

protected:
	explicit GpuMemoryAllocator(const CommandQueues& queues) noexcept;

	void AssertOwner(std::source_location location = std::source_location::current()) const noexcept;
	void RegisterRecord(GpuAllocationRecord& record, RhiResourceHandle handle) noexcept;

	// The record comes back retained; the caller releases its recording lifetime.
	GpuAllocationRecord* RetainRecordingRecord(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept;

	// The coordinator's lookup of a resource that has not been released.
	GpuAllocationRecord* FindLiveRecord(RhiResourceHandle resource) const noexcept;

	// Records need the native allocator, so a backend calls this before it destroys that allocator.
	void DestroyPendingRecords() noexcept;

private:
	friend struct GpuAllocationRecord;

	// Host memory that is not coherent needs these to exchange bytes with the GPU.
	virtual bool FlushMappedRange(const GpuAllocationRecord& buffer, std::uint64_t offsetInBytes, std::uint64_t sizeInBytes) noexcept = 0;
	virtual bool InvalidateMappedRange(const GpuAllocationRecord& buffer) noexcept = 0;

	struct RecordingSnapshot;

	void UnregisterRecord(GpuAllocationRecord& record) noexcept;
	void DrainReleases(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) noexcept;

	Threading::OwnerThread m_owner{"GPU memory allocator"};
	const CommandQueues m_queues;
	mutable std::mutex m_recordsMutex;
	std::vector<GpuAllocationRecord*> m_liveRecords;

	// The coordinator owns the pending list. Destroying a record acquires the records mutex.
	std::vector<std::unique_ptr<GpuAllocationRecord>> m_pendingReleases;
	std::atomic<std::shared_ptr<const RecordingSnapshot>> m_recordingSnapshot;
};
