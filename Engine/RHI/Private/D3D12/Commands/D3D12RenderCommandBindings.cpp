#include "D3D12/Commands/D3D12RenderCommandList.h"

#include "D3D12/D3D12RenderHardwareInterface.h"
#include "D3D12/D3D12TypeConversions.h"

void D3D12RenderCommandList::BindConstantBuffer(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuVirtualAddress gpuAddress) noexcept
{
	if (bindPoint == ERhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootConstantBufferView(bindingIndex, gpuAddress);
	}
	else
	{
		m_commandList->SetComputeRootConstantBufferView(bindingIndex, gpuAddress);
	}
}

void D3D12RenderCommandList::BindShaderResource(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuVirtualAddress gpuAddress) noexcept
{
	if (bindPoint == ERhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootShaderResourceView(bindingIndex, gpuAddress);
	}
	else
	{
		m_commandList->SetComputeRootShaderResourceView(bindingIndex, gpuAddress);
	}
}

void D3D12RenderCommandList::BindUnorderedAccess(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuVirtualAddress gpuAddress) noexcept
{
	if (bindPoint == ERhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootUnorderedAccessView(bindingIndex, gpuAddress);
	}
	else
	{
		m_commandList->SetComputeRootUnorderedAccessView(bindingIndex, gpuAddress);
	}
}

void D3D12RenderCommandList::BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept
{
	const D3D12_GPU_DESCRIPTOR_HANDLE descriptor = D3D12TypeConversions::ToGpuDescriptor(baseDescriptor);
	if (bindPoint == ERhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootDescriptorTable(bindingIndex, descriptor);
	}
	else
	{
		m_commandList->SetComputeRootDescriptorTable(bindingIndex, descriptor);
	}
}

void D3D12RenderCommandList::SetPushConstants(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, std::uint32_t num32BitValues, const void* data, std::uint32_t destOffsetIn32BitValues) noexcept
{
	if (bindPoint == ERhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRoot32BitConstants(bindingIndex, num32BitValues, data, destOffsetIn32BitValues);
	}
	else
	{
		m_commandList->SetComputeRoot32BitConstants(bindingIndex, num32BitValues, data, destOffsetIn32BitValues);
	}
}

void D3D12RenderCommandList::BindAccelerationStructure(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept
{
	ID3D12Resource* const nativeResource = D3D12TypeConversions::ToResource(resource);
	if (nativeResource != nullptr)
	{
		BindShaderResource(bindPoint, bindingIndex, nativeResource->GetGPUVirtualAddress());
	}
}

void D3D12RenderCommandList::BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableBinding tableBinding) noexcept
{
	if (tableBinding)
	{
		const D3D12_GPU_DESCRIPTOR_HANDLE descriptor = m_owner.ResolveDescriptorTableGpuHandle(tableBinding.Table, tableBinding.DescriptorIndex);
		BindDescriptorTable(bindPoint, bindingIndex, RhiGpuDescriptorHandle{descriptor.ptr});
	}
}
