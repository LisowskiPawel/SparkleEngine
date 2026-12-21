#include "PCH.h"
#include "D3D12/Descriptors/D3D12DescriptorHeapManager.h"

#include "D3D12/Commands/D3D12RenderCommandList.h"
#include "Resources/RhiResourceView.h"

static_assert(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV == 0 && D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER == 1 && D3D12_DESCRIPTOR_HEAP_TYPE_RTV == 2 && D3D12_DESCRIPTOR_HEAP_TYPE_DSV == 3);

D3D12DescriptorHeapManager::D3D12DescriptorHeapManager(D3D12Rhi& rhi) :
    m_heaps{
        D3D12DescriptorAllocator(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, D3D12_MAX_SHADER_VISIBLE_DESCRIPTOR_HEAP_SIZE_TIER_2, L"CBVSRVUAVHeap"),
        D3D12DescriptorAllocator(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, D3D12_MAX_SHADER_VISIBLE_SAMPLER_HEAP_SIZE, L"SamplerHeap"),
        D3D12DescriptorAllocator(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 4096, L"RenderTargetHeap"),
        D3D12DescriptorAllocator(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 4096, L"DepthStencilHeap")},
    m_copySource(rhi, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, RhiResourceViewHandle::MaximumRecordCount, L"ResourceViewCopySourceHeap")
{
}

void D3D12DescriptorHeapManager::BindGlobalDescriptorState(D3D12RenderCommandList& commandList) const
{
	ID3D12DescriptorHeap* const heaps[] = {m_heaps[D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV].GetHeap(), m_heaps[D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER].GetHeap()};
	commandList.SetShaderVisibleDescriptorHeaps(static_cast<std::uint32_t>(_countof(heaps)), heaps);
}
