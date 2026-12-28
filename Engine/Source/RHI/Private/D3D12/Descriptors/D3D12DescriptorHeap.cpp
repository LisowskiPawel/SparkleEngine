// One D3D12 descriptor heap and the ranges handed out of it.

#include "D3D12/Descriptors/D3D12DescriptorHeap.h"

#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Diagnostics/D3D12Result.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogD3D12DescriptorAllocator, "RHI.D3D12.Descriptors");

D3D12DescriptorHeap::D3D12DescriptorHeap(D3D12Device& device, D3D12_DESCRIPTOR_HEAP_TYPE type, D3D12_DESCRIPTOR_HEAP_FLAGS flags, UINT count, const wchar_t* name) noexcept :
	m_capacity(count)
{
	const D3D12_DESCRIPTOR_HEAP_DESC heapDesc{.Type = type, .NumDescriptors = count, .Flags = flags};
	const auto& nativeDevice = device.GetNativeDevice();
	const HRESULT heapResult = nativeDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(m_heap.ReleaseAndGetAddressOf()));
	D3D12Result::RequireSuccess(heapResult, "ID3D12Device::CreateDescriptorHeap", LogD3D12DescriptorAllocator);
	m_heap->SetName(name);
	m_first.Increment = nativeDevice->GetDescriptorHandleIncrementSize(type);
	m_first.Cpu = m_heap->GetCPUDescriptorHandleForHeapStart();

	const bool bFlagsSet = (flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0;
	if (bFlagsSet)
	{
		m_first.Gpu = m_heap->GetGPUDescriptorHandleForHeapStart();
	}

	D3D12MA::VIRTUAL_BLOCK_DESC blockDesc{};
	blockDesc.Size = count;
	const HRESULT blockResult = D3D12MA::CreateVirtualBlock(&blockDesc, m_block.ReleaseAndGetAddressOf());
	D3D12Result::RequireSuccess(blockResult, "D3D12MA::CreateVirtualBlock", LogD3D12DescriptorAllocator);
}

D3D12DescriptorHeap::~D3D12DescriptorHeap() noexcept
{
	m_block->Clear();
}

D3D12DescriptorHandle D3D12DescriptorHeap::Allocate(UINT count)
{
	const bool bMissingCount = count == 0;
	if (bMissingCount)
	{
		return {};
	}

	std::lock_guard<std::mutex> lock(m_mutex);
	D3D12MA::VIRTUAL_ALLOCATION_DESC allocationDesc{};
	allocationDesc.Size = count;

	D3D12MA::VirtualAllocation allocation{};
	UINT64 offset = 0;
	const HRESULT result = m_block->Allocate(&allocationDesc, &allocation, &offset);
	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		Diagnostics::Fatal(LogD3D12DescriptorAllocator, __FILE__, __LINE__, "Descriptor heap cannot allocate the requested contiguous range.");
	}

	const UINT index = static_cast<UINT>(offset);
	m_allocations.emplace(index, allocation);
	D3D12DescriptorHandle resolvedAllocate = {.Index = index, .Increment = m_first.Increment, .Cpu = m_first.GetCPU(index), .Gpu = m_first.GetGPU(index)};
	return resolvedAllocate;
}

void D3D12DescriptorHeap::Free(const D3D12DescriptorHandle& handle, UINT count) noexcept
{
	const bool bHasDescriptors = handle.IsValid() && count != 0;
	if (bHasDescriptors)
	{
		FreeRange(handle.Index, count);
	}
}

void D3D12DescriptorHeap::Free(D3D12_CPU_DESCRIPTOR_HANDLE cpu) noexcept
{
	const bool bInvalidAddress = cpu.ptr < m_first.Cpu.ptr || m_first.Increment == 0;
	if (bInvalidAddress)
	{
		return;
	}

	const auto offset = cpu.ptr - m_first.Cpu.ptr;
	const auto index = offset / m_first.Increment;
	const bool bValidIndex = offset % m_first.Increment == 0 && index < m_capacity;
	if (bValidIndex)
	{
		FreeRange(static_cast<UINT>(index), 1);
	}
}

void D3D12DescriptorHeap::FreeRange(UINT index, UINT count) noexcept
{
	std::lock_guard<std::mutex> lock(m_mutex);
	const auto allocation = m_allocations.find(index);
	const bool bMissingAllocation = allocation == m_allocations.end();
	if (bMissingAllocation)
	{
		Diagnostics::Fatal(LogD3D12DescriptorAllocator, __FILE__, __LINE__, "Descriptor range is not allocated.");
	}

	D3D12MA::VIRTUAL_ALLOCATION_INFO allocationInfo{};
	m_block->GetAllocationInfo(allocation->second, &allocationInfo);
	const bool bAllocationInfoSizeDiffers = allocationInfo.Size != count;
	if (bAllocationInfoSizeDiffers)
	{
		Diagnostics::Fatal(LogD3D12DescriptorAllocator, __FILE__, __LINE__, "Descriptor release must cover the complete allocated range.");
	}

	m_block->FreeAllocation(allocation->second);
	m_allocations.erase(allocation);
}
