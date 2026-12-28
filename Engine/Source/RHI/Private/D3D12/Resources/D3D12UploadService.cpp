// Records the D3D12 copies that move staged data into buffers and textures.

#include "D3D12/Resources/D3D12UploadService.h"

#include "D3D12/Commands/D3D12CommandList.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"

#include <vector>

static ID3D12Resource* GetNativeResource(const GpuAllocationRecord& record) noexcept
{
	return static_cast<const D3D12GpuAllocationRecord&>(record).Resource.Get();
}

static ID3D12GraphicsCommandList* GetNativeList(const RhiCommandList& commandList) noexcept
{
	return static_cast<const D3D12CommandList&>(commandList).GetD3D12CommandList();
}

static void RecordFinalState(ID3D12GraphicsCommandList& commandList, ID3D12Resource* destination, RhiResourceState finalState) noexcept
{
	const D3D12_RESOURCE_STATES nativeState = D3D12TypeConversions::ToResourceStates(finalState);
	if (nativeState != D3D12_RESOURCE_STATE_COPY_DEST)
	{
		const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(destination, D3D12_RESOURCE_STATE_COPY_DEST, nativeState);
		commandList.ResourceBarrier(1, &barrier);
	}
}

std::uint64_t D3D12UploadService::GetBufferCapacity(const GpuAllocationRecord& destination) const noexcept
{
	const D3D12_RESOURCE_DESC desc = GetNativeResource(destination)->GetDesc();
	return desc.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER ? desc.Width : 0;
}

// The first copy promotes the buffer from the common state, in which it was created, to the copy destination state.
void D3D12UploadService::RecordBufferUpload(
	RhiCommandList& commandList,
	const GpuAllocationRecord& destination,
	const GpuAllocationRecord& staging,
	std::uint64_t sizeInBytes,
	RhiResourceState finalState) noexcept
{
	ID3D12GraphicsCommandList& nativeList = *GetNativeList(commandList);
	ID3D12Resource* const buffer = GetNativeResource(destination);
	const auto& nativeResource = GetNativeResource(staging);
	nativeList.CopyBufferRegion(buffer, 0, nativeResource, 0, sizeInBytes);
	RecordFinalState(nativeList, buffer, finalState);
}

std::uint64_t D3D12UploadService::GetTextureStagingSize(const GpuAllocationRecord& destination, const RhiTextureUploadDesc& textureUpload) const noexcept
{
	ID3D12Resource* const texture = GetNativeResource(destination);
	const bool bBuffer = texture->GetDesc().Dimension == D3D12_RESOURCE_DIMENSION_BUFFER;
	if (bBuffer)
	{
		return 0;
	}
	const auto subresourceCount = textureUpload.GetSubresourceCount();
	return GetRequiredIntermediateSize(texture, 0, subresourceCount);
}

bool D3D12UploadService::RecordTextureUpload(
	RhiCommandList& commandList,
	const GpuAllocationRecord& destination,
	const GpuAllocationRecord& staging,
	const RhiTextureUploadDesc& textureUpload,
	RhiResourceState finalState)
{
	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	const auto subresourceCount = textureUpload.GetSubresourceCount();
	subresources.reserve(subresourceCount);
	std::span<const std::uint8_t> texels = textureUpload.GetPayload();
	for (const RhiTextureMipUploadData& mip : textureUpload.Subresources)
	{
		subresources.push_back({.pData = texels.data(), .RowPitch = static_cast<LONG_PTR>(mip.RowPitch), .SlicePitch = static_cast<LONG_PTR>(mip.SlicePitch)});
		texels = texels.subspan(mip.SlicePitch);
	}

	ID3D12GraphicsCommandList& nativeList = *GetNativeList(commandList);
	ID3D12Resource* const texture = GetNativeResource(destination);
	const auto& nativeResource = GetNativeResource(staging);
	const auto textureUploadSubresourceCount = textureUpload.GetSubresourceCount();
	auto* const subresourcesData = subresources.data();
	const auto uploadedBytes = UpdateSubresources(&nativeList, texture, nativeResource, 0, 0, textureUploadSubresourceCount, subresourcesData);
	if (uploadedBytes == 0)
	{
		return false;
	}
	RecordFinalState(nativeList, texture, finalState);
	return true;
}
