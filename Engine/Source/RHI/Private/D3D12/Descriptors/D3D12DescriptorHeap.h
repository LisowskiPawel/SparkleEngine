// Owns a D3D12 descriptor heap and hands out its slots.

#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHandle.h"

#include <D3D12MemAlloc.h>
#include <mutex>
#include <unordered_map>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Device;

class D3D12DescriptorHeap final
{
public:
	D3D12DescriptorHeap(D3D12Device& device, D3D12_DESCRIPTOR_HEAP_TYPE type, D3D12_DESCRIPTOR_HEAP_FLAGS flags, UINT count, const wchar_t* name) noexcept;
	~D3D12DescriptorHeap() noexcept;

	ID3D12DescriptorHeap* GetNativeHeap() const noexcept
	{
		auto nativeHeap = m_heap.Get();
		return nativeHeap;
	}

	D3D12DescriptorHandle Allocate(UINT count = 1);
	void Free(const D3D12DescriptorHandle& handle, UINT count = 1) noexcept;
	void Free(D3D12_CPU_DESCRIPTOR_HANDLE cpu) noexcept;

private:
	void FreeRange(UINT index, UINT count) noexcept;

	ComPtr<ID3D12DescriptorHeap> m_heap;
	ComPtr<D3D12MA::VirtualBlock> m_block;
	D3D12DescriptorHandle m_first;
	UINT m_capacity;
	std::unordered_map<UINT, D3D12MA::VirtualAllocation> m_allocations;
	std::mutex m_mutex;
};
