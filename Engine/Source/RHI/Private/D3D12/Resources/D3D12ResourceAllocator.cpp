// Creates the D3D12 side of the buffers and textures that clients describe.

#include "D3D12/Resources/D3D12ResourceAllocator.h"

#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"

D3D12ResourceAllocator::D3D12ResourceAllocator(D3D12GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	RhiResourceAllocator(memoryAllocator, capabilities),
	m_memoryAllocator(memoryAllocator)
{
}

std::unique_ptr<GpuAllocationRecord> D3D12ResourceAllocator::CreateNativeTexture(
	const RhiTextureResourceDesc& desc,
	RhiResourceState initialState,
	RhiMemoryResidencyClass residencyClass,
	std::wstring_view debugName)
{
	const D3D12_RESOURCE_DESC resourceDesc = D3D12TypeConversions::BuildTextureResourceDesc(desc);
	const D3D12_RESOURCE_STATES resourceState = D3D12TypeConversions::ToResourceStates(initialState);
	const D3D12_CLEAR_VALUE clearValue = D3D12TypeConversions::BuildClearValue(desc.ClearValue);
	const bool bHasClearValue = desc.ClearValue.ValueType != RhiClearValueType::None;
	auto nativeTexture = m_memoryAllocator.CreateTexture(resourceDesc, resourceState, bHasClearValue ? &clearValue : nullptr, residencyClass, debugName);
	return nativeTexture;
}

std::unique_ptr<GpuAllocationRecord> D3D12ResourceAllocator::CreateNativeBuffer(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	const D3D12_RESOURCE_DESC resourceDesc = D3D12TypeConversions::BuildBufferResourceDesc(desc);
	auto nativeBuffer = m_memoryAllocator.CreateBuffer(resourceDesc, residencyClass, debugName);
	return nativeBuffer;
}

RhiGpuVirtualAddress D3D12ResourceAllocator::GetAccelerationStructureAddress(RhiOwnedResourceHandle resource) const noexcept
{
	const GpuAllocationRecord* const record = GetGpuAllocationRecord(resource);
	const auto accelerationStructureAddress = record != nullptr ? m_memoryAllocator.GetBufferAddress(*record) : 0;
	return accelerationStructureAddress;
}

bool D3D12ResourceAllocator::SupportsUnorderedAccess(RhiResourceHandle resource) const noexcept
{
	ID3D12Resource* const nativeResource = D3D12TypeConversions::ToResource(resource);
	const bool bUnorderedAccess = nativeResource != nullptr && (nativeResource->GetDesc().Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) != 0;
	return bUnorderedAccess;
}
