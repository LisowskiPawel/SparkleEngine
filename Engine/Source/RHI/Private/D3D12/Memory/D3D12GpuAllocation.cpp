#include "D3D12/Memory/D3D12GpuAllocation.h"

#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"

#include <D3D12MemAlloc.h>

D3D12GpuHeapRecord::D3D12GpuHeapRecord() noexcept = default;
D3D12GpuHeapRecord::~D3D12GpuHeapRecord() noexcept = default;
D3D12GpuAllocationRecord::D3D12GpuAllocationRecord() noexcept = default;

D3D12GpuAllocationRecord::~D3D12GpuAllocationRecord() noexcept
{
	if (Owner != nullptr)
	{
		Owner->UnregisterAllocationRecord(*this);
	}
	if (CpuMappedAddress != nullptr)
	{
		Resource->Unmap(0, nullptr);
	}

	Resource.Reset();
	if (ParentHeap != nullptr)
	{
		--ParentHeap->AliasingResourceCount;
	}
}

D3D12GpuAllocationRecord* GetD3D12GpuAllocationRecord(RhiOwnedResourceHandle handle) noexcept
{
	return static_cast<D3D12GpuAllocationRecord*>(handle.Value);
}

ID3D12Resource* GetD3D12Resource(RhiOwnedResourceHandle handle) noexcept
{
	D3D12GpuAllocationRecord* const record = GetD3D12GpuAllocationRecord(handle);
	return record != nullptr ? record->Resource.Get() : nullptr;
}

D3D12GpuHeapRecord* GetD3D12GpuHeapRecord(RhiOwnedMemoryBlockHandle handle) noexcept
{
	return static_cast<D3D12GpuHeapRecord*>(handle.Value);
}
