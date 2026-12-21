#pragma once

#include "D3D12DescriptorAllocator.h"

#include <array>

class D3D12RenderCommandList;

class D3D12DescriptorHeapManager final
{
public:
	explicit D3D12DescriptorHeapManager(D3D12Rhi& rhi);

	void BindGlobalDescriptorState(D3D12RenderCommandList& commandList) const;

	D3D12DescriptorAllocator& GetAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type) noexcept { return m_heaps[type]; }

	D3D12DescriptorAllocator& GetCopySourceAllocator() noexcept { return m_copySource; }

private:
	std::array<D3D12DescriptorAllocator, D3D12_DESCRIPTOR_HEAP_TYPE_NUM_TYPES> m_heaps;
	D3D12DescriptorAllocator m_copySource;
};
