#include "D3D12/Memory/D3D12RecordingResourceTable.h"

#include "D3D12/Memory/D3D12GpuAllocation.h"

#include <algorithm>
#include <cassert>
#include <vector>

struct D3D12RecordingResourceTable::ResourceEntry final
{
	std::uintptr_t ResourceValue = 0;
	D3D12GpuAllocationRecord* Record = nullptr;
};

struct D3D12RecordingResourceTable::ReadView final
{
	~ReadView() noexcept;

	std::vector<ResourceEntry> Resources;
};

D3D12RecordingResourceTable::ReadView::~ReadView() noexcept
{
	for (const ResourceEntry& entry : Resources)
	{
		if (entry.Record != nullptr)
		{
			entry.Record->RecordingLifetime.Release();
		}
	}
}

D3D12RecordingResourceTable::D3D12RecordingResourceTable() noexcept = default;
D3D12RecordingResourceTable::~D3D12RecordingResourceTable() noexcept = default;

void D3D12RecordingResourceTable::Publish(std::span<D3D12GpuAllocationRecord* const> records) noexcept
{
	std::shared_ptr<ReadView> readView = BuildReadView(records);
	m_readView.store(std::shared_ptr<const ReadView>(std::move(readView)), std::memory_order_release);
}

RhiRecordingResourceLifetime* D3D12RecordingResourceTable::Retain(RhiResourceHandle resource) const noexcept
{
	const std::shared_ptr<const ReadView> readView = m_readView.load(std::memory_order_acquire);
	if (readView == nullptr)
	{
		return {};
	}

	const ResourceEntry* const entry = FindResourceEntry(*readView, resource);
	return entry != nullptr ? entry->Record->RecordingLifetime.Retain() : nullptr;
}

std::shared_ptr<D3D12RecordingResourceTable::ReadView> D3D12RecordingResourceTable::BuildReadView(std::span<D3D12GpuAllocationRecord* const> records)
{
	auto readView = std::make_shared<ReadView>();
	readView->Resources.reserve(records.size());

	for (D3D12GpuAllocationRecord* record : records)
	{
		if (record == nullptr || record->bPendingRelease || record->Resource == nullptr)
		{
			continue;
		}

		record->RecordingLifetime.Retain();
		readView->Resources.push_back(ResourceEntry{.ResourceValue = reinterpret_cast<std::uintptr_t>(record->Resource.Get()), .Record = record});
	}

	std::ranges::sort(readView->Resources, {}, &ResourceEntry::ResourceValue);
	return readView;
}

const D3D12RecordingResourceTable::ResourceEntry* D3D12RecordingResourceTable::FindResourceEntry(const ReadView& readView, RhiResourceHandle resource) noexcept
{
	if (!resource)
	{
		return nullptr;
	}

	const std::uintptr_t resourceValue = reinterpret_cast<std::uintptr_t>(resource.Value);
	const auto found = std::ranges::lower_bound(readView.Resources, resourceValue, {}, &ResourceEntry::ResourceValue);
	return found != readView.Resources.end() && found->ResourceValue == resourceValue ? &*found : nullptr;
}
