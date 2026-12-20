#include "PCH.h"
#include "D3D12/Resources/D3D12UploadService.h"

#include "D3D12/Commands/D3D12RenderCommandList.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/D3DX12Includes.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Resources/D3D12ResourceService.h"

#include <utility>
#include <vector>

static D3D12RenderCommandList* GetUploadCommandList(RenderCommandList& commandList) noexcept
{
	if (commandList.GetBackendApi() != ERhiBackendApi::D3D12)
	{
		return nullptr;
	}
	auto& nativeList = static_cast<D3D12RenderCommandList&>(commandList);
	return nativeList.IsCoordinatorRecording() && nativeList.GetD3D12CommandList() ? &nativeList : nullptr;
}

D3D12UploadService::D3D12UploadService(D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resources) noexcept :
	m_memoryAllocator(memoryAllocator),
	m_resources(resources)
{
}

bool D3D12UploadService::UploadBuffer(RenderCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, ResourceState finalState, std::wstring_view debugName)
{
	auto* nativeList = GetUploadCommandList(commandList);
	auto* destinationRecord = GetD3D12GpuAllocationRecord(destination);
	if (!nativeList || !destinationRecord || !destinationRecord->Resource || data.empty())
	{
		return false;
	}
	auto* destinationBuffer = destinationRecord->Resource.Get();
	const auto desc = destinationBuffer->GetDesc();
	if (desc.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER || data.size() > desc.Width)
	{
		return false;
	}

	const auto stagingName = debugName.empty() ? L"BufferUpload" : debugName;
	auto staging = m_memoryAllocator.CreateInitializedUploadBuffer(data, RhiMemoryCategory::Upload, stagingName);
	if (!staging)
	{
		return false;
	}

	nativeList->GetD3D12CommandList()->CopyBufferRegion(destinationBuffer, 0, staging->Resource.Get(), 0, data.size());
	FinishUpload(*nativeList, *destinationRecord, std::move(staging), finalState);
	return true;
}

bool D3D12UploadService::UploadTexture(
	RenderCommandList& commandList,
	RhiOwnedResourceHandle destination,
	const RhiTextureUploadDesc& textureUpload,
	ResourceState finalState,
	std::wstring_view debugName)
{
	auto* nativeList = GetUploadCommandList(commandList);
	auto* destinationRecord = GetD3D12GpuAllocationRecord(destination);
	if (!nativeList || !destinationRecord || !destinationRecord->Resource || !textureUpload.IsValid())
	{
		return false;
	}

	auto* destinationTexture = destinationRecord->Resource.Get();
	const auto subresourceCount = textureUpload.GetSubresourceCount();
	const auto uploadBufferSize = GetRequiredIntermediateSize(destinationTexture, 0, subresourceCount);
	if (uploadBufferSize == 0)
	{
		return false;
	}

	const auto desc = CD3DX12_RESOURCE_DESC::Buffer(uploadBufferSize);
	const auto stagingName = debugName.empty() ? L"TextureUpload" : debugName;
	auto staging = m_memoryAllocator.CreateBuffer(desc, D3D12_RESOURCE_STATE_GENERIC_READ, RhiMemoryCategory::Upload, RhiMemoryResidencyClass::HostUpload, stagingName);
	if (!staging || !staging->Resource)
	{
		return false;
	}

	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	subresources.reserve(subresourceCount);
	auto bytes = textureUpload.GetPayload();
	for (const auto& mip : textureUpload.Subresources)
	{
		subresources.push_back({.pData = bytes.data(), .RowPitch = static_cast<LONG_PTR>(mip.RowPitch), .SlicePitch = static_cast<LONG_PTR>(mip.SlicePitch)});
		bytes = bytes.subspan(mip.SlicePitch);
	}

	const auto uploadedBytes = UpdateSubresources(nativeList->GetD3D12CommandList(), destinationTexture, staging->Resource.Get(), 0, 0, subresourceCount, subresources.data());
	if (uploadedBytes == 0)
	{
		return false;
	}

	FinishUpload(*nativeList, *destinationRecord, std::move(staging), finalState);
	return true;
}

void D3D12UploadService::FinishUpload(D3D12RenderCommandList& commandList, D3D12GpuAllocationRecord& destination, std::unique_ptr<D3D12GpuAllocationRecord> staging, ResourceState finalState)
{
	const auto submittedState = commandList.GetQueueType() == ERhiQueueType::Copy ? ResourceState::Common : finalState;
	const auto nativeState = D3D12TypeConversions::ToResourceStates(submittedState);
	if (nativeState != D3D12_RESOURCE_STATE_COPY_DEST)
	{
		const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(destination.Resource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, nativeState);
		commandList.GetD3D12CommandList()->ResourceBarrier(1, &barrier);
	}

	commandList.TrackResource(RhiResourceHandle{destination.Resource.Get()});
	commandList.TrackResource(RhiResourceHandle{staging->Resource.Get()});
	m_resources.ReleaseOwnedResource(MakeD3D12OwnedResourceHandle(std::move(staging)));
}
