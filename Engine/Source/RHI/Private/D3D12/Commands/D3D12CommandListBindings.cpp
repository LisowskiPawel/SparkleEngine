#include "D3D12/Commands/D3D12CommandList.h"

#include "D3D12/Commands/D3D12RecordingUploadAllocator.h"
#include "D3D12/Device/D3D12DynamicRhi.h"
#include "D3D12/D3D12TypeConversions.h"

bool D3D12CommandList::BindConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const void* data, std::uint32_t sizeInBytes)
{
	if (data == nullptr || sizeInBytes == 0)
	{
		return false;
	}
	const auto gpuAddress = m_recordingUploadPage.AllocateAndCopy(data, sizeInBytes);
	if (gpuAddress == 0)
	{
		return false;
	}
	if (bindPoint == RhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootConstantBufferView(bindingIndex, gpuAddress);
	}
	else
	{
		m_commandList->SetComputeRootConstantBufferView(bindingIndex, gpuAddress);
	}
	return true;
}

void D3D12CommandList::BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept
{
	const D3D12_GPU_DESCRIPTOR_HANDLE descriptor = D3D12TypeConversions::ToGpuDescriptor(baseDescriptor);
	if (bindPoint == RhiBindPoint::Graphics)
	{
		m_commandList->SetGraphicsRootDescriptorTable(bindingIndex, descriptor);
	}
	else
	{
		m_commandList->SetComputeRootDescriptorTable(bindingIndex, descriptor);
	}
}

void D3D12CommandList::BindAccelerationStructure(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept
{
	ID3D12Resource* const nativeResource = D3D12TypeConversions::ToResource(resource);
	if (nativeResource == nullptr)
	{
		return;
	}
	const auto gpuAddress = nativeResource->GetGPUVirtualAddress();
	if (bindPoint == RhiBindPoint::Graphics)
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
	if (tableBinding)
	{
		const D3D12_GPU_DESCRIPTOR_HANDLE descriptor = m_owner.ResolveDescriptorTableGpuHandle(tableBinding);
		BindDescriptorTable(bindPoint, bindingIndex, RhiGpuDescriptorHandle{descriptor.ptr});
	}
}
