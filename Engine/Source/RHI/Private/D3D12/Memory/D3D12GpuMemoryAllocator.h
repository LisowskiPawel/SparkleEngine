#pragma once

#include "Core/Public/Threading/ThreadOwnership.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "RHI/Public/Memory/RhiMemoryTypes.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <mutex>
#include <span>
#include <string_view>
#include <vector>
#include <wrl/client.h>

struct IDXGIAdapter;

namespace D3D12MA
{
	class Allocator;
}

class RhiRecordingResourceLifetime;
class RhiRecordingResourceSnapshot;

class D3D12GpuMemoryAllocator final
{
public:
	D3D12GpuMemoryAllocator(IDXGIAdapter* adapter, ID3D12Device* device) noexcept;
	~D3D12GpuMemoryAllocator() noexcept;

	D3D12GpuMemoryAllocator(const D3D12GpuMemoryAllocator&) = delete;
	D3D12GpuMemoryAllocator& operator=(const D3D12GpuMemoryAllocator&) = delete;
	D3D12GpuMemoryAllocator(D3D12GpuMemoryAllocator&&) = delete;
	D3D12GpuMemoryAllocator& operator=(D3D12GpuMemoryAllocator&&) = delete;

	void SetCurrentFrameIndex(std::uint32_t frameIndex) noexcept;
	// A command slot owns its upload pages on the recording thread. Every other resource belongs to the coordinator.
	std::unique_ptr<D3D12GpuAllocationRecord> CreateResource(
		const D3D12_RESOURCE_DESC& resourceDesc,
		D3D12_RESOURCE_STATES initialState,
		RhiMemoryResidencyClass residencyClass,
		std::wstring_view debugName,
		bool bRecordingSlotOwned = false) noexcept;
	std::unique_ptr<D3D12GpuAllocationRecord> CreateInitializedUploadBuffer(
		std::span<const std::byte> bytes,
		std::wstring_view debugName,
		std::uint64_t alignment = 0,
		HRESULT* mapStatus = nullptr) noexcept;
	std::unique_ptr<D3D12GpuMemoryBlockRecord> CreateTransientMemoryBlock(RhiTransientAllocationPool pool, std::uint64_t sizeInBytes, std::uint64_t alignment, std::wstring_view debugName) noexcept;
	std::unique_ptr<D3D12GpuAllocationRecord> CreateAliasingResource(
		D3D12GpuMemoryBlockRecord& heap,
		std::uint64_t heapOffset,
		const D3D12_RESOURCE_DESC& resourceDesc,
		D3D12_RESOURCE_STATES initialState,
		const D3D12_CLEAR_VALUE* optimizedClearValue,
		std::wstring_view debugName) noexcept;

	void PublishRecordingReadView() noexcept;
	void ClearRecordingReadView() noexcept;
	// Workers see only the published view. The coordinator can also retain resources created after publication.
	RhiRecordingResourceLifetime* RetainRecordingResource(RhiResourceHandle resource, bool bCoordinatorRecording) const noexcept;

private:
	friend struct D3D12GpuAllocationRecord;

	std::unique_ptr<D3D12GpuAllocationRecord> RegisterResource(std::unique_ptr<D3D12GpuAllocationRecord> record, std::wstring_view debugName) noexcept;
	void UnregisterAllocationRecord(D3D12GpuAllocationRecord& record) noexcept;

	Threading::OwnerThread m_owner{"D3D12 GPU memory allocator"};
	Microsoft::WRL::ComPtr<D3D12MA::Allocator> m_allocator;
	mutable std::mutex m_recordsMutex;
	std::vector<D3D12GpuAllocationRecord*> m_liveRecords;
	std::atomic<std::shared_ptr<const RhiRecordingResourceSnapshot>> m_recordingResources;
};
