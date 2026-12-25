#pragma once

#include "D3D12/Descriptors/D3D12DescriptorHeap.h"

class D3D12CommandList;

class D3D12DescriptorHeaps final
{
public:
	explicit D3D12DescriptorHeaps(D3D12Device& device);

	void BindGlobalDescriptorState(D3D12CommandList& commandList) const;

	D3D12DescriptorHeap& GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE type) noexcept;

	D3D12DescriptorHeap& GetCopySourceHeap() noexcept { return m_copySource; }

private:
	D3D12DescriptorHeap m_shaderResources;
	D3D12DescriptorHeap m_renderTargets;
	D3D12DescriptorHeap m_depthStencils;
	D3D12DescriptorHeap m_copySource;
};
