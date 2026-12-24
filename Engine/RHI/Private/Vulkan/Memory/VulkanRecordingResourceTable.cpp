#include "Vulkan/Memory/VulkanRecordingResourceTable.h"

#include "Memory/RhiRecordingResourceSnapshot.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <vector>

struct VulkanRecordingResourceTable::ReadView final
{
	explicit ReadView(std::size_t capacity) :
	    Resources(capacity)
	{
		Records.reserve(capacity);
	}

	RhiRecordingResourceSnapshot Resources;
	std::vector<const VulkanGpuAllocationRecord*> Records;
};

VulkanRecordingResourceTable::VulkanRecordingResourceTable() noexcept = default;
VulkanRecordingResourceTable::~VulkanRecordingResourceTable() noexcept = default;

void VulkanRecordingResourceTable::Publish(std::span<VulkanGpuAllocationRecord* const> records) noexcept
{
	std::shared_ptr<const ReadView> readView = BuildReadView(records);
	m_readView.store(std::move(readView), std::memory_order_release);
}

bool VulkanRecordingResourceTable::Resolve(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept
{
	const auto readView = m_readView.load(std::memory_order_acquire);
	const auto* entry = readView ? readView->Resources.Find(resource) : nullptr;
	if (!entry)
	{
		return false;
	}
	outResource = readView->Records[entry->ResourceIndex]->Native;
	return true;
}

RhiRecordingResourceLifetime* VulkanRecordingResourceTable::Retain(RhiResourceHandle resource) const noexcept
{
	const auto readView = m_readView.load(std::memory_order_acquire);
	const auto* entry = readView ? readView->Resources.Find(resource) : nullptr;
	return entry ? entry->Lifetime->Retain() : nullptr;
}

std::shared_ptr<VulkanRecordingResourceTable::ReadView> VulkanRecordingResourceTable::BuildReadView(std::span<VulkanGpuAllocationRecord* const> records)
{
	auto readView = std::make_shared<ReadView>(records.size());
	for (VulkanGpuAllocationRecord* record : records)
	{
		// The command slot retains upload pages through its queue token.
		if (record->bRecordingSlotOwned || record->bPendingRelease)
		{
			continue;
		}
		const auto index = readView->Records.size();
		readView->Records.push_back(record);
		readView->Resources.Add(GetVulkanResourceHandle(*record), record->RecordingLifetime, index);
	}
	readView->Resources.SortByHandle();
	return readView;
}
