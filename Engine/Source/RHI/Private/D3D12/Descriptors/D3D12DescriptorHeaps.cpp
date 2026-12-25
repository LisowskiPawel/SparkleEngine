#include "D3D12/Descriptors/D3D12DescriptorHeaps.h"

#include "D3D12/Commands/D3D12CommandList.h"
#include "RHI/Public/Resources/RhiResourceView.h"

D3D12DescriptorHeaps::D3D12DescriptorHeaps(D3D12Device& device) :
	m_shaderResources(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, D3D12_MAX_SHADER_VISIBLE_DESCRIPTOR_HEAP_SIZE_TIER_2, L"CBVSRVUAVHeap"),
	m_renderTargets(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 4096, L"RenderTargetHeap"),
	m_depthStencils(device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 4096, L"DepthStencilHeap"),
	m_copySource(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, RhiResourceViewHandle::MaximumRecordCount, L"ResourceViewCopySourceHeap")
{
}

void D3D12DescriptorHeaps::BindGlobalDescriptorState(D3D12CommandList& commandList) const
{
	ID3D12DescriptorHeap* const heap = m_shaderResources.GetNativeHeap();
	commandList.GetD3D12CommandList()->SetDescriptorHeaps(1, &heap);
}

D3D12DescriptorHeap& D3D12DescriptorHeaps::GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE type) noexcept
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
