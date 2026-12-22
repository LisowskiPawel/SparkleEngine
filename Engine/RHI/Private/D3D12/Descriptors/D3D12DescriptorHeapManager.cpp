#include "PCH.h"
#include "D3D12/Descriptors/D3D12DescriptorHeapManager.h"

#include "D3D12/Commands/D3D12RenderCommandList.h"
#include "Resources/RhiResourceView.h"

D3D12DescriptorHeapManager::D3D12DescriptorHeapManager(D3D12Rhi& rhi) :
    m_shaderResources(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, D3D12_MAX_SHADER_VISIBLE_DESCRIPTOR_HEAP_SIZE_TIER_2, L"CBVSRVUAVHeap"),
    m_renderTargets(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 4096, L"RenderTargetHeap"),
    m_depthStencils(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 4096, L"DepthStencilHeap"),
    m_copySource(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, RhiResourceViewHandle::MaximumRecordCount, L"ResourceViewCopySourceHeap")
{
}

void D3D12DescriptorHeapManager::BindGlobalDescriptorState(D3D12RenderCommandList& commandList) const
{
	ID3D12DescriptorHeap* const heap = m_shaderResources.GetHeap();
	commandList.SetShaderVisibleDescriptorHeaps(1, &heap);
}

D3D12DescriptorAllocator& D3D12DescriptorHeapManager::GetAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type) noexcept
{
	switch (type)
	{
		case D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV:
			return m_shaderResources;
		case D3D12_DESCRIPTOR_HEAP_TYPE_RTV:
			return m_renderTargets;
		case D3D12_DESCRIPTOR_HEAP_TYPE_DSV:
			return m_depthStencils;
		default:
			std::terminate();
	}
}
