#pragma once

#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "Memory/RhiRecordingResourceLifetime.h"

#include <cstdint>
#include <d3d12.h>
#include <wrl/client.h>

#include <string>

namespace D3D12MA
{
	class Allocation;
}

class D3D12GpuMemoryAllocator;

struct D3D12GpuMemoryBlockRecord final
{
	Microsoft::WRL::ComPtr<D3D12MA::Allocation> Allocation;
	std::uint32_t AliasingResourceCount = 0;
	RhiRecordingResourceLifetime RecordingLifetime;

	D3D12GpuMemoryBlockRecord() noexcept;
	~D3D12GpuMemoryBlockRecord() noexcept;

	D3D12GpuMemoryBlockRecord(const D3D12GpuMemoryBlockRecord&) = delete;
	D3D12GpuMemoryBlockRecord& operator=(const D3D12GpuMemoryBlockRecord&) = delete;
	D3D12GpuMemoryBlockRecord(D3D12GpuMemoryBlockRecord&&) = delete;
	D3D12GpuMemoryBlockRecord& operator=(D3D12GpuMemoryBlockRecord&&) = delete;
};

struct D3D12GpuAllocationRecord final
{
	Microsoft::WRL::ComPtr<D3D12MA::Allocation> Allocation;
	Microsoft::WRL::ComPtr<ID3D12Resource> Resource;
	D3D12GpuMemoryBlockRecord* ParentMemoryBlock = nullptr;
	std::wstring DebugName;
	D3D12GpuMemoryAllocator* Owner = nullptr;
	bool bPendingRelease = false;
	bool bRecordingSlotOwned = false;
	// Set only while the resource stays mapped for its whole lifetime.
	void* CpuMappedAddress = nullptr;
	RhiRecordingResourceLifetime RecordingLifetime;

	D3D12GpuAllocationRecord() noexcept;
	~D3D12GpuAllocationRecord() noexcept;

	D3D12GpuAllocationRecord(const D3D12GpuAllocationRecord&) = delete;
	D3D12GpuAllocationRecord& operator=(const D3D12GpuAllocationRecord&) = delete;
	D3D12GpuAllocationRecord(D3D12GpuAllocationRecord&&) = delete;
	D3D12GpuAllocationRecord& operator=(D3D12GpuAllocationRecord&&) = delete;

	// The command slot retains its upload pages through its queue token, so recordings never look them up.
	bool IsExposed() const noexcept { return !bRecordingSlotOwned && !bPendingRelease; }
};

D3D12GpuAllocationRecord* GetD3D12GpuAllocationRecord(RhiOwnedResourceHandle handle) noexcept;
ID3D12Resource* GetD3D12Resource(RhiOwnedResourceHandle handle) noexcept;
D3D12GpuMemoryBlockRecord* GetD3D12GpuMemoryBlockRecord(RhiOwnedMemoryBlockHandle handle) noexcept;
