#include "PCH.h"

#include "D3D12/Capture/D3D12TextureReadback.h"

#include "Capture/RhiCaptureFormat.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "D3D12/Resources/D3D12ResourceService.h"

#include <d3dx12.h>
#include <cstring>
#include <utility>

D3D12TextureReadback::D3D12TextureReadback(D3D12Rhi& rhi, D3D12GpuMemoryAllocator& memoryAllocator, D3D12ResourceService& resourceService) noexcept :
	m_rhi(rhi),
	m_memoryAllocator(memoryAllocator),
	m_resourceService(resourceService)
{
}

D3D12TextureReadback::PendingReadback::~PendingReadback() noexcept
{
	if (Submission.IsValid())
	{
		DeviceOwner->WaitForSubmission(Submission);
	}
	if (Buffer != nullptr)
	{
		ResourceService->ReleaseOwnedResource(MakeD3D12OwnedResourceHandle(std::move(Buffer)));
	}
}

static void RecordTransition(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource, ResourceState before, ResourceState after) noexcept
{
	if (before == after)
	{
		return;
	}

	const auto source = D3D12TypeConversions::ToResourceStates(before);
	const auto target = D3D12TypeConversions::ToResourceStates(after);
	const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(resource, source, target, 0);
	commandList->ResourceBarrier(1, &barrier);
}

std::unique_ptr<RhiTextureReadback> D3D12TextureReadback::BeginTextureReadback(const RhiTextureCaptureRequest& request) noexcept
{
	ID3D12Device* const device = m_rhi.GetDevice().Get();
	ID3D12Resource* const sourceResource = static_cast<ID3D12Resource*>(request.Resource.Value);
	if (device == nullptr || sourceResource == nullptr)
	{
		return {};
	}

	const D3D12_RESOURCE_DESC sourceDesc = sourceResource->GetDesc();
	const bool bTexture2D = sourceDesc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D && sourceDesc.SampleDesc.Count == 1;
	const bool bFormatSupported = IsRhiCaptureFormatSupported(request.SourceFormat) && sourceDesc.Format == D3D12TypeConversions::ToDxgiFormat(request.SourceFormat);
	if (!bTexture2D || !bFormatSupported)
	{
		return {};
	}

	auto pending = std::make_unique<PendingReadback>();
	pending->DeviceOwner = &m_rhi;
	pending->ResourceService = &m_resourceService;
	UINT64 rowSizeInBytes = 0;
	device->GetCopyableFootprints(&sourceDesc, 0, 1, 0, &pending->Footprint, nullptr, &rowSizeInBytes, &pending->TotalBytes);
	if (pending->TotalBytes == 0 || !std::in_range<UINT>(rowSizeInBytes))
	{
		return {};
	}

	pending->Output = {
		.Result = {.FrameId = request.FrameId},
		.Width = pending->Footprint.Footprint.Width,
		.Height = pending->Footprint.Footprint.Height,
		.RowPitch = static_cast<UINT>(rowSizeInBytes),
		.Format = request.SourceFormat
	};
	const auto readbackDesc = CD3DX12_RESOURCE_DESC::Buffer(pending->TotalBytes);
	pending->Buffer = m_memoryAllocator.CreateBuffer(readbackDesc, D3D12_RESOURCE_STATE_COPY_DEST, RhiMemoryCategory::Readback, RhiMemoryResidencyClass::HostReadback, L"Texture capture readback");
	if (!pending->Buffer || !RecordReadbackCopy(*pending, request) || !SubmitReadback(*pending, request.Resource))
	{
		return {};
	}
	return pending;
}

bool D3D12TextureReadback::RecordReadbackCopy(PendingReadback& pending, const RhiTextureCaptureRequest& request) noexcept
{
	ID3D12Device* const device = m_rhi.GetDevice().Get();

	const HRESULT allocatorResult = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&pending.CommandAllocator));
	if (FAILED(allocatorResult))
	{
		return false;
	}

	const HRESULT commandListResult = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, pending.CommandAllocator.Get(), nullptr, IID_PPV_ARGS(&pending.CommandList));
	if (FAILED(commandListResult))
	{
		return false;
	}

	ID3D12Resource* const sourceResource = static_cast<ID3D12Resource*>(request.Resource.Value);
	RecordTransition(pending.CommandList.Get(), sourceResource, request.SourceState, ResourceState::CopySource);
	D3D12_TEXTURE_COPY_LOCATION sourceLocation{};
	sourceLocation.pResource = sourceResource;
	sourceLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
	D3D12_TEXTURE_COPY_LOCATION destinationLocation{};
	destinationLocation.pResource = pending.Buffer->Resource.Get();
	destinationLocation.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
	destinationLocation.PlacedFootprint = pending.Footprint;
	pending.CommandList->CopyTextureRegion(&destinationLocation, 0, 0, 0, &sourceLocation, nullptr);
	RecordTransition(pending.CommandList.Get(), sourceResource, ResourceState::CopySource, request.SourceState);
	return SUCCEEDED(pending.CommandList->Close());
}

bool D3D12TextureReadback::SubmitReadback(PendingReadback& pending, RhiResourceHandle source) noexcept
{
	auto* sourceLifetime = m_memoryAllocator.RetainRecordingResource(source);
	if (sourceLifetime == nullptr)
	{
		sourceLifetime = m_memoryAllocator.RetainCoordinatorRecordingResource(source);
	}

	ID3D12CommandList* const commandLists[] = {pending.CommandList.Get()};
	pending.Submission = m_rhi.SubmitCommandLists(ERhiQueueType::Graphics, commandLists);
	if (sourceLifetime != nullptr)
	{
		sourceLifetime->Release(pending.Submission);
	}
	return pending.Submission.IsValid();
}

RhiCaptureReadback D3D12TextureReadback::PendingReadback::ReadPixels() noexcept
{
	auto& readback = Output;
	void* mappedData = nullptr;
	const D3D12_RANGE readRange{0, static_cast<SIZE_T>(TotalBytes)};
	const HRESULT mapResult = Buffer->Resource->Map(0, &readRange, &mappedData);
	if (FAILED(mapResult) || mappedData == nullptr)
	{
		return {.Result = {.FrameId = readback.Result.FrameId, .FailureReason = "D3D12 texture readback could not be mapped"}};
	}

	readback.Pixels.resize(static_cast<std::size_t>(readback.RowPitch) * readback.Height);
	const auto* source = static_cast<const std::byte*>(mappedData) + Footprint.Offset;
	for (std::size_t row = 0; row < readback.Height; ++row)
	{
		std::memcpy(readback.Pixels.data() + row * readback.RowPitch, source + row * Footprint.Footprint.RowPitch, readback.RowPitch);
	}
	const D3D12_RANGE writeRange{0, 0};
	Buffer->Resource->Unmap(0, &writeRange);
	readback.Result.bSucceeded = true;
	return std::move(readback);
}

bool D3D12TextureReadback::PendingReadback::TryTake(RhiCaptureReadback& readback) noexcept
{
	if (!Submission.IsValid() || !DeviceOwner->IsSubmissionComplete(Submission))
	{
		return false;
	}
	readback = ReadPixels();
	Submission = {};
	return true;
}
