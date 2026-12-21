#include "Vulkan/Memory/VulkanRecordingResourceTable.h"

#include "Memory/RhiRecordingResourceSnapshot.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <algorithm>
#include <iterator>
#include <tuple>
#include <vector>

struct VulkanRecordingResourceTable::AddressEntry final
{
	VkDeviceAddress Address;
	std::size_t ResourceIndex;
};

struct VulkanRecordingResourceTable::ReadView final
{
	explicit ReadView(std::size_t capacity) : Resources(capacity)
	{
		Records.reserve(capacity);
		ExactAddresses.reserve(capacity);
		BufferAddresses.reserve(capacity);
	}

	RhiRecordingResourceSnapshot Resources;
	std::vector<const VulkanGpuAllocationRecord*> Records;
	std::vector<AddressEntry> ExactAddresses;
	std::vector<AddressEntry> BufferAddresses;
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

bool VulkanRecordingResourceTable::Resolve(RhiGpuVirtualAddress address, VulkanRecordingResource& outResource) const noexcept
{
	const auto readView = m_readView.load(std::memory_order_acquire);
	if (!readView || address == 0)
	{
		return false;
	}

	const RhiResourceHandle handle{.Value = reinterpret_cast<void*>(address)};
	const auto* entry = readView->Resources.Find(handle);
	const auto* record = entry ? readView->Records[entry->ResourceIndex] : FindExactAddress(*readView, address);
	if (!record)
	{
		record = FindBufferAddress(*readView, address);
	}
	if (!record)
	{
		return false;
	}
	outResource = record->Native;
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
		if (const auto address = record->Native.DeviceAddress)
		{
			readView->ExactAddresses.push_back({address, index});
		}
		if (const auto address = record->Native.BufferDeviceAddress)
		{
			readView->BufferAddresses.push_back({address, index});
		}
	}
	readView->Resources.SortByHandle();
	const auto addressOrder = [](const AddressEntry& entry) { return std::tie(entry.Address, entry.ResourceIndex); };
	std::ranges::sort(readView->ExactAddresses, {}, addressOrder);
	std::ranges::sort(readView->BufferAddresses, {}, addressOrder);
	return readView;
}

const VulkanGpuAllocationRecord* VulkanRecordingResourceTable::FindExactAddress(const ReadView& readView, RhiGpuVirtualAddress address) noexcept
{
	const auto found = std::ranges::lower_bound(readView.ExactAddresses, address, {}, &AddressEntry::Address);
	return found != readView.ExactAddresses.end() && found->Address == address ? readView.Records[found->ResourceIndex] : nullptr;
}

const VulkanGpuAllocationRecord* VulkanRecordingResourceTable::FindBufferAddress(const ReadView& readView, RhiGpuVirtualAddress address) noexcept
{
	const auto after = std::ranges::upper_bound(readView.BufferAddresses, address, {}, &AddressEntry::Address);
	if (after == readView.BufferAddresses.begin())
	{
		return nullptr;
	}

	const auto baseAddress = std::prev(after)->Address;
	const auto firstAtBase = std::ranges::lower_bound(readView.BufferAddresses, baseAddress, {}, &AddressEntry::Address);
	for (auto candidate = firstAtBase; candidate != after; ++candidate)
	{
		const auto* record = readView.Records[candidate->ResourceIndex];
		if (address - baseAddress < record->Native.ResourceSizeInBytes)
		{
			return record;
		}
	}
	return nullptr;
}
