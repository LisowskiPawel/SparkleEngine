// Records D3D12 root arguments: constant buffers, acceleration structures and descriptor tables.

#include "D3D12/Commands/D3D12CommandList.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Descriptors/D3D12DescriptorAllocator.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"

bool D3D12CommandList::RecordConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const GpuAllocationRecord& page, std::uint64_t offsetInBytes, std::uint32_t) noexcept
{
	const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = static_cast<const D3D12GpuAllocationRecord&>(page).Resource->GetGPUVirtualAddress() + offsetInBytes;
	const bool bIsGraphics = bindPoint == RhiBindPoint::Graphics;
	if (bIsGraphics)
	{
		m_commandList->SetGraphicsRootConstantBufferView(bindingIndex, gpuAddress);
	}
	else
	{
		m_commandList->SetComputeRootConstantBufferView(bindingIndex, gpuAddress);
	}

	return true;
}

void D3D12CommandList::BindAccelerationStructure(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept
{
	const D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = ResolveBufferAddress(resource);
	const bool bIsGraphics = bindPoint == RhiBindPoint::Graphics;
	if (bIsGraphics)
	{
		m_commandList->SetGraphicsRootShaderResourceView(bindingIndex, gpuAddress);
	}
	else
	{
		m_commandList->SetComputeRootShaderResourceView(bindingIndex, gpuAddress);
	}
}

void D3D12CommandList::BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept
{
	const bool bHasTableBinding = static_cast<bool>(tableBinding);
	if (bHasTableBinding)
	{
		const D3D12_GPU_DESCRIPTOR_HANDLE descriptor = m_descriptorAllocator.GetDescriptorTableGpuHandle(tableBinding);
		BindDescriptorTable(bindPoint, bindingIndex, RhiGpuDescriptorHandle{descriptor.ptr});
	}
}

void D3D12CommandList::BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept
{
	const D3D12_GPU_DESCRIPTOR_HANDLE descriptor = D3D12TypeConversions::ToGpuDescriptor(baseDescriptor);
	const bool bIsGraphics = bindPoint == RhiBindPoint::Graphics;
	if (bIsGraphics)
	{
		m_commandList->SetGraphicsRootDescriptorTable(bindingIndex, descriptor);
	}
	else
	{
		m_commandList->SetComputeRootDescriptorTable(bindingIndex, descriptor);
	}
}
