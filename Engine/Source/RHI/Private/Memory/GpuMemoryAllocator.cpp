// What every backend's GPU memory allocator shares: its live allocations and their destruction once the GPU has finished with them.

#include "Memory/GpuMemoryAllocator.h"

#include <algorithm>
#include <cstring>

static std::uintptr_t HandleValue(const GpuAllocationRecord* record) noexcept
{
	return reinterpret_cast<std::uintptr_t>(record->Handle.Value);
}

// The records that recording threads may use, sorted by handle. Each stays retained until the view is replaced.
struct GpuMemoryAllocator::RecordingSnapshot final
{
	~RecordingSnapshot() noexcept
	{
		for (GpuAllocationRecord* record : Records)
		{
			record->RecordingLifetime.Release();
		}
	}

	GpuAllocationRecord* Find(RhiResourceHandle handle) const noexcept
	{
		const auto found = std::ranges::lower_bound(Records, reinterpret_cast<std::uintptr_t>(handle.Value), {}, HandleValue);
		return found != Records.end() && (*found)->Handle.Value == handle.Value ? *found : nullptr;
	}

	std::vector<GpuAllocationRecord*> Records;
};

GpuAllocationRecord::~GpuAllocationRecord() noexcept
{
	if (Owner != nullptr)
	{
		Owner->UnregisterRecord(*this);
	}
}

GpuMemoryAllocator::GpuMemoryAllocator(const CommandQueues& queues) noexcept :
	m_queues(queues)
{
}

GpuMemoryAllocator::~GpuMemoryAllocator() noexcept = default;

void GpuMemoryAllocator::AssertOwner(std::source_location location) const noexcept
{
	m_owner.AssertAccess(location);
}

void GpuMemoryAllocator::RegisterRecord(GpuAllocationRecord& record, RhiResourceHandle handle) noexcept
{
	if (!record.bRecordingSlotOwned)
	{
		AssertOwner();
	}
	record.Owner = this;
	record.Handle = handle;
	std::scoped_lock lock(m_recordsMutex);
	m_liveRecords.push_back(&record);
}

void GpuMemoryAllocator::UnregisterRecord(GpuAllocationRecord& record) noexcept
{
	if (!record.bRecordingSlotOwned)
	{
		AssertOwner();
	}
	std::scoped_lock lock(m_recordsMutex);
	std::erase(m_liveRecords, &record);
}

bool GpuMemoryAllocator::WriteBuffer(const GpuAllocationRecord& buffer, std::uint64_t offsetInBytes, std::span<const std::byte> bytes) noexcept
{
	const std::span<std::byte> memory = buffer.CpuMemory;
	if (offsetInBytes > memory.size() || bytes.size() > memory.size() - offsetInBytes)
	{
		return false;
	}

	auto* const bytesData = bytes.data();
	const auto byteCount = bytes.size();
	std::memcpy(memory.data() + offsetInBytes, bytesData, byteCount);
	return FlushMappedRange(buffer, offsetInBytes, bytes.size());
}

std::span<const std::byte> GpuMemoryAllocator::ReadBuffer(const GpuAllocationRecord& buffer) noexcept
{
	return InvalidateMappedRange(buffer) ? buffer.CpuMemory : std::span<std::byte>{};
}

void GpuMemoryAllocator::QueueDestroyResource(std::unique_ptr<GpuAllocationRecord> record) noexcept
{
	AssertOwner();
	if (record == nullptr)
	{
		return;
	}

	// Command lists track only the resources they name. The GPU reaches others through descriptors and acceleration
	// structures, so a released resource waits for everything submitted so far.
	for (const auto& queue : m_queues)
	{
		const auto lastSubmittedToken = queue->GetLastSubmittedToken();
		record->RecordingLifetime.MarkUsed(lastSubmittedToken);
	}
	record->bPendingRelease = true;
	m_pendingReleases.push_back(std::move(record));
}

void GpuMemoryAllocator::DrainCompletedReleases() noexcept
{
	AssertOwner();
	if (m_pendingReleases.empty())
	{
		return;
	}

	std::array<std::uint64_t, RhiQueueTypeCount> completedValues{};
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		completedValues[queueIndex] = m_queues[queueIndex]->GetCompletedSubmissionValue();
	}
	DrainReleases(completedValues);
}

void GpuMemoryAllocator::FlushPendingReleases() noexcept
{
	AssertOwner();
	m_recordingSnapshot.store(nullptr, std::memory_order_release);
	std::array<std::uint64_t, RhiQueueTypeCount> completedValues{};
	completedValues.fill(UINT64_MAX);
	DrainReleases(completedValues);
}

void GpuMemoryAllocator::DrainReleases(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) noexcept
{
	std::erase_if(m_pendingReleases, [&completedValues](const auto& record) { return record->RecordingLifetime.CanRetire(completedValues); });
}

void GpuMemoryAllocator::DestroyPendingRecords() noexcept
{
	// The snapshot references lifetimes inside the pending records.
	m_recordingSnapshot.store(nullptr, std::memory_order_release);
	m_pendingReleases.clear();
}

void GpuMemoryAllocator::RefreshRecordingSnapshot() noexcept
{
	AssertOwner();
	auto snapshot = std::make_shared<RecordingSnapshot>();
	{
		std::scoped_lock lock(m_recordsMutex);
		const auto liveRecordCount = m_liveRecords.size();
		snapshot->Records.reserve(liveRecordCount);
		for (GpuAllocationRecord* record : m_liveRecords)
		{
			if (record->IsExposed())
			{
				record->RecordingLifetime.Retain();
				snapshot->Records.push_back(record);
			}
		}
	}
	std::ranges::sort(snapshot->Records, {}, HandleValue);
	m_recordingSnapshot.store(std::move(snapshot), std::memory_order_release);
}

RhiRecordingResourceLifetime* GpuMemoryAllocator::RetainRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept
{
	GpuAllocationRecord* const record = RetainRecordingRecord(resource, bCoordinatorRecording);
	return record != nullptr ? &record->RecordingLifetime : nullptr;
}

GpuAllocationRecord* GpuMemoryAllocator::RetainRecordingRecord(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept
{
	// The loaded view keeps its records alive until this function has taken its own reference.
	const auto snapshot = m_recordingSnapshot.load(std::memory_order_acquire);
	GpuAllocationRecord* record = snapshot ? snapshot->Find(resource) : nullptr;
	if (record == nullptr && bCoordinatorRecording)
	{
		record = FindLiveRecord(resource);
	}
	if (record != nullptr)
	{
		record->RecordingLifetime.Retain();
	}
	return record;
}

GpuAllocationRecord* GpuMemoryAllocator::FindLiveRecord(RhiResourceHandle resource) const noexcept
{
	AssertOwner();
	std::scoped_lock lock(m_recordsMutex);
	const auto record = std::ranges::find_if(m_liveRecords, [resource](const GpuAllocationRecord* candidate) { return candidate->IsExposed() && candidate->Handle.Value == resource.Value; });
	return record != m_liveRecords.end() ? *record : nullptr;
}
