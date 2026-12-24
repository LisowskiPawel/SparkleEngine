#pragma once

#include "D3D12/Descriptors/D3D12DescriptorAllocator.h"

class D3D12RenderCommandList;

class D3D12DescriptorHeapManager final
{
public:
	explicit D3D12DescriptorHeapManager(D3D12Rhi& rhi);

	void BindGlobalDescriptorState(D3D12RenderCommandList& commandList) const;

	D3D12DescriptorAllocator& GetAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type) noexcept;

	D3D12DescriptorAllocator& GetCopySourceAllocator() noexcept { return m_copySource; }

private:
	D3D12DescriptorAllocator m_shaderResources;
	D3D12DescriptorAllocator m_renderTargets;
	D3D12DescriptorAllocator m_depthStencils;
	D3D12DescriptorAllocator m_copySource;
};
