// Places resource views and descriptor tables in the D3D12 descriptor heaps.

#include "D3D12/Descriptors/D3D12DescriptorAllocator.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Commands/D3D12CommandList.h"
#include "D3D12/Descriptors/D3D12DescriptorHeaps.h"
#include "D3D12/Descriptors/D3D12ResourceViews.h"
#include "D3D12/Device/D3D12Device.h"

#include <algorithm>

D3D12DescriptorAllocator::D3D12DescriptorAllocator(D3D12Device& device, D3D12DescriptorHeaps& descriptorHeaps, const RhiCapabilities& capabilities) noexcept :
	RhiDescriptorAllocator(capabilities),
	m_device(device),
	m_descriptorHeaps(descriptorHeaps)
{
}

D3D12DescriptorAllocator::~D3D12DescriptorAllocator() noexcept
{
	for (std::uint32_t frameIndex = 0; frameIndex < kRhiMaxFrameSlotCount; ++frameIndex)
	{
		FreeRetiredShaderVisibleDescriptors(frameIndex);
	}

	for (std::uint32_t slot = 0; slot < m_descriptorTables.size(); ++slot)
	{
		DestroyNativeTable(slot);
	}

	for (std::uint32_t slot = 0; slot < m_resourceViews.size(); ++slot)
	{
		DestroyNativeView(slot);
	}
}

void D3D12DescriptorAllocator::BeginFrame(std::uint32_t frameIndex) noexcept
{
	RhiDescriptorAllocator::BeginFrame(frameIndex);
	FreeRetiredShaderVisibleDescriptors(frameIndex);
	m_currentFrameIndex = frameIndex;
}

void D3D12DescriptorAllocator::BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept
{
	ID3D12DescriptorHeap* const heap = GetShaderResourceDescriptorHeap();
	static_cast<D3D12CommandList&>(commandList).GetD3D12CommandList()->SetDescriptorHeaps(1, &heap);
}

ID3D12DescriptorHeap* D3D12DescriptorAllocator::GetShaderResourceDescriptorHeap() const noexcept
{
	auto shaderResourceDescriptorHeap = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).GetNativeHeap();
	return shaderResourceDescriptorHeap;
}

D3D12DescriptorHandle D3D12DescriptorAllocator::AllocateShaderVisibleDescriptor()
{
	auto allocateShaderVisibleDescriptor = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).Allocate();
	return allocateShaderVisibleDescriptor;
}

void D3D12DescriptorAllocator::RetireShaderVisibleDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpu) noexcept
{
	m_retiredShaderVisibleDescriptors[m_currentFrameIndex].push_back(cpu);
}

void D3D12DescriptorAllocator::FreeRetiredShaderVisibleDescriptors(std::uint32_t frameIndex) noexcept
{
	D3D12DescriptorHeap& heap = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	for (const D3D12_CPU_DESCRIPTOR_HANDLE cpu : m_retiredShaderVisibleDescriptors[frameIndex])
	{
		heap.Free(cpu);
	}

	m_retiredShaderVisibleDescriptors[frameIndex].clear();
}

bool D3D12DescriptorAllocator::CreateNativeView(std::uint32_t slot, const RhiResourceViewDesc& desc)
{
	const D3D12_DESCRIPTOR_HEAP_TYPE heapType = GetD3D12ViewHeapType(desc);
	const bool bShaderVisible = heapType == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	ResourceViewRecord record{.HeapType = heapType, .NativeHandle = m_descriptorHeaps.GetHeap(heapType).Allocate()};
	if (bShaderVisible)
	{
		record.CopySource = m_descriptorHeaps.GetCopySourceHeap().Allocate();
	}

	ID3D12Device& nativeDevice = *m_device.GetNativeDevice().Get();
	const auto cpuHandle = record.GetCpuHandle();
	WriteD3D12ResourceView(nativeDevice, desc, cpuHandle);
	if (bShaderVisible)
	{
		const auto cpu = record.NativeHandle.GetCPU();
		const auto copySourceCpu = record.CopySource.GetCPU();
		nativeDevice.CopyDescriptorsSimple(1, cpu, copySourceCpu, heapType);
	}

	const auto resourceViewCount = m_resourceViews.size();
	const auto viewCount = std::max<std::size_t>(resourceViewCount, slot + 1u);
	m_resourceViews.resize(viewCount);
	m_resourceViews[slot] = record;

	return true;
}

void D3D12DescriptorAllocator::DestroyNativeView(std::uint32_t slot) noexcept
{
	ResourceViewRecord& record = m_resourceViews[slot];
	m_descriptorHeaps.GetHeap(record.HeapType).Free(record.NativeHandle);
	m_descriptorHeaps.GetCopySourceHeap().Free(record.CopySource);
	record = {};
}

bool D3D12DescriptorAllocator::CreateNativeTable(std::uint32_t slot, std::span<const std::uint32_t> viewSlots)
{
	const bool bShaderVisible = std::ranges::all_of(
		viewSlots,
		[this](std::uint32_t viewSlot)
		{
			const bool bCopySourceValid = m_resourceViews[viewSlot].CopySource.IsValid();
			return bCopySourceValid;
		});
	if (!bShaderVisible)
	{
		return false;
	}

	const auto descriptorCount = static_cast<std::uint32_t>(viewSlots.size());
	const D3D12DescriptorHandle table = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).Allocate(descriptorCount);
	for (std::uint32_t index = 0; index < descriptorCount; ++index)
	{
		const D3D12_CPU_DESCRIPTOR_HANDLE source = m_resourceViews[viewSlots[index]].CopySource.GetCPU();
		const auto cpu = table.GetCPU(index);
		m_device.GetNativeDevice()->CopyDescriptorsSimple(1, cpu, source, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	}

	const auto descriptorTableCount = m_descriptorTables.size();
	const auto tableCount = std::max<std::size_t>(descriptorTableCount, slot + 1u);
	m_descriptorTables.resize(tableCount);
	m_descriptorTables[slot] = {.DescriptorCount = descriptorCount, .NativeHandle = table};

	return true;
}

void D3D12DescriptorAllocator::DestroyNativeTable(std::uint32_t slot) noexcept
{
	DescriptorTableRecord& record = m_descriptorTables[slot];
	m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV).Free(record.NativeHandle, record.DescriptorCount);
	record = {};
}

D3D12_GPU_DESCRIPTOR_HANDLE D3D12DescriptorAllocator::GetDescriptorTableGpuHandle(RhiDescriptorTableHandle table) const noexcept
{
	const std::uint32_t slot = m_descriptorTableSlots.Find(table.Value);
	const auto descriptorTableGpuHandle = slot != RhiDescriptorSlots::InvalidIndex ? m_descriptorTables[slot].NativeHandle.GetGPU() : D3D12_GPU_DESCRIPTOR_HANDLE{};
	return descriptorTableGpuHandle;
}

RhiCpuDescriptorHandle D3D12DescriptorAllocator::GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept
{
	const std::uint32_t slot = m_resourceViewSlots.Find(view.Value);
	const auto resourceViewCpuHandle = slot != RhiDescriptorSlots::InvalidIndex ? RhiCpuDescriptorHandle{m_resourceViews[slot].GetCpuHandle().ptr} : RhiCpuDescriptorHandle{};
	return resourceViewCpuHandle;
}

RhiGpuDescriptorHandle D3D12DescriptorAllocator::GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept
{
	const std::uint32_t slot = m_resourceViewSlots.Find(view.Value);
	const auto resourceViewGpuHandle = slot != RhiDescriptorSlots::InvalidIndex ? RhiGpuDescriptorHandle{m_resourceViews[slot].NativeHandle.GetGPU().ptr} : RhiGpuDescriptorHandle{};
	return resourceViewGpuHandle;
}

NativeTextureViewInfo D3D12DescriptorAllocator::ResolveNativeTextureViewInfo(RhiResourceViewHandle, RhiResourceHandle resource, RhiResourceState state) const noexcept
{
	const auto resourceStates = D3D12TypeConversions::ToResourceStates(state);
	auto nativeTextureViewInfo = NativeTextureViewInfo{.Resource = NativeResourceHandle{resource.Value}, .NativeState = static_cast<std::uint32_t>(resourceStates)};
	return nativeTextureViewInfo;
}
