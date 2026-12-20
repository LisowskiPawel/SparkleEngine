#pragma once

#include "Commands/RhiQueue.h"
#include "Resources/RhiResourceHandles.h"

#include <atomic>
#include <memory>
#include <span>

struct D3D12GpuAllocationRecord;

class RhiRecordingResourceLifetime;

class D3D12RecordingResourceTable final
{
public:
	D3D12RecordingResourceTable() noexcept;
	~D3D12RecordingResourceTable() noexcept;

	D3D12RecordingResourceTable(const D3D12RecordingResourceTable&) = delete;
	D3D12RecordingResourceTable& operator=(const D3D12RecordingResourceTable&) = delete;
	D3D12RecordingResourceTable(D3D12RecordingResourceTable&&) = delete;
	D3D12RecordingResourceTable& operator=(D3D12RecordingResourceTable&&) = delete;

private:
	friend class D3D12GpuMemoryAllocator;

	void Publish(std::span<D3D12GpuAllocationRecord* const> records) noexcept;
	RhiRecordingResourceLifetime* Retain(RhiResourceHandle resource) const noexcept;

	struct ResourceEntry;
	struct ReadView;

	static std::shared_ptr<ReadView> BuildReadView(std::span<D3D12GpuAllocationRecord* const> records);
	static const ResourceEntry* FindResourceEntry(const ReadView& readView, RhiResourceHandle resource) noexcept;

	std::atomic<std::shared_ptr<const ReadView>> m_readView;
};
