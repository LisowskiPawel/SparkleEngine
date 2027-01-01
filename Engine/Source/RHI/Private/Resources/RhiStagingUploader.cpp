// Copies buffer and texture contents from the CPU into GPU memory through staging buffers.

#include "RHI/Public/Resources/RhiStagingUploader.h"

#include "Formats/PixelFormatLayout.h"
#include "Memory/GpuMemoryAllocator.h"
#include "RHI/Public/Commands/RhiCommandList.h"

#include <algorithm>
#include <bit>

RhiStagingUploader::RhiStagingUploader(GpuMemoryAllocator& memoryAllocator) noexcept :
	m_memoryAllocator(memoryAllocator)
{
}

RhiStagingUploader::~RhiStagingUploader() noexcept = default;

static RhiResourceState GetSubmittedState(const RhiCommandList& commandList, RhiResourceState finalState) noexcept
{
	const auto submittedState = commandList.GetQueueType() == RhiQueueType::Copy ? RhiResourceState::Common : finalState;
	return submittedState;
}

bool RhiStagingUploader::UploadBuffer(RhiCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, RhiResourceState finalState, std::wstring_view debugName)
{
	const GpuAllocationRecord* const buffer = GetGpuAllocationRecord(destination);
	const bool bCannotRecord = buffer == nullptr || !commandList.IsCoordinatorRecording();
	if (bCannotRecord)
	{
		return false;
	}

	const bool bInvalidSize = data.empty() || data.size() > GetBufferCapacity(*buffer);
	if (bInvalidSize)
	{
		return false;
	}

	const std::wstring_view stagingName = debugName.empty() ? L"BufferUpload" : debugName;
	std::unique_ptr<GpuAllocationRecord> staging = m_memoryAllocator.CreateHostBuffer(GpuHostBufferKind::Staging, data.size(), stagingName);
	const bool bStagingFailed = staging == nullptr || !m_memoryAllocator.WriteBuffer(*staging, 0, data);
	if (bStagingFailed)
	{
		return false;
	}

	const RhiResourceState submittedState = GetSubmittedState(commandList, finalState);
	RecordBufferUpload(commandList, *buffer, *staging, data.size(), submittedState);
	RetireStaging(commandList, *buffer, std::move(staging));

	return true;
}

bool RhiStagingUploader::UploadTexture(
	RhiCommandList& commandList,
	RhiOwnedResourceHandle destination,
	const RhiTextureUploadDesc& textureUpload,
	RhiResourceState finalState,
	std::wstring_view debugName)
{
	const GpuAllocationRecord* const texture = GetGpuAllocationRecord(destination);
	const bool bCannotUpload = texture == nullptr || !commandList.IsCoordinatorRecording();
	const bool bInvalidUpload = bCannotUpload || !textureUpload.IsValid();
	if (bInvalidUpload)
	{
		return false;
	}

	const std::uint64_t stagingSize = GetTextureStagingSize(*texture, textureUpload);
	const std::wstring_view stagingName = debugName.empty() ? L"TextureUpload" : debugName;
	std::unique_ptr<GpuAllocationRecord> staging = stagingSize != 0 ? m_memoryAllocator.CreateHostBuffer(GpuHostBufferKind::Staging, stagingSize, stagingName) : nullptr;
	const RhiResourceState submittedState = GetSubmittedState(commandList, finalState);
	const bool bRecordFailed = staging == nullptr || !RecordTextureUpload(commandList, *texture, *staging, textureUpload, submittedState);
	if (bRecordFailed)
	{
		return false;
	}

	RetireStaging(commandList, *texture, std::move(staging));
	return true;
}

void RhiStagingUploader::RetireStaging(RhiCommandList& commandList, const GpuAllocationRecord& destination, std::unique_ptr<GpuAllocationRecord> staging) noexcept
{
	commandList.TrackResource(destination.Handle);
	commandList.TrackResource(staging->Handle);
	m_memoryAllocator.QueueDestroyResource(std::move(staging));
}

bool RhiTextureUploadDesc::IsValid() const noexcept
{
	const bool bHasArea = Width != 0 && Height != 0;
	const bool bExtentValid = bHasArea && ArraySize != 0;
	const bool bCubeLayout = ArraySize == 6 && Width == Height;
	const bool bValidCube = IsCube() && bCubeLayout;
	const bool bDimensionValid = Dimension == RhiTextureDimension::Texture2D || bValidCube;
	const bool bMipCountValid = MipCount != 0 && MipCount <= std::bit_width(std::max(Width, Height));
	const bool bSubresourceCountValid = Subresources.size() == static_cast<std::size_t>(MipCount) * ArraySize;
	const bool bShapeValid = bExtentValid && bDimensionValid;
	const bool bCountsValid = bMipCountValid && bSubresourceCountValid;
	const bool bTextureLayoutValid = bShapeValid && bCountsValid;
	const bool bPayloadValid = PixelFormatHasColorAspect(Format) && PayloadOffset <= Bytes.size();
	const bool bInvalidTexture = !bTextureLayoutValid || !bPayloadValid;
	if (bInvalidTexture)
	{
		return false;
	}

	auto remaining = Bytes.size() - PayloadOffset;
	const bool bCompressed = PixelFormatBytesPerTexel(Format) == 0;
	for (std::size_t index = 0; index < Subresources.size(); ++index)
	{
		const auto& mip = Subresources[index];
		const auto mipIndex = static_cast<std::uint32_t>(index % MipCount);
		const auto width = std::max(1u, Width >> mipIndex);
		const auto height = std::max(1u, Height >> mipIndex);
		const std::uint64_t rowBytes = PixelFormatRowBytes(Format, width);
		const std::uint64_t rows = bCompressed ? (static_cast<std::uint64_t>(height) + 3) / 4 : height;
		const bool bRowValid = rowBytes != 0 && mip.RowPitch == rowBytes;
		const bool bMipExtentValid = mip.Width == width && mip.Height == height;
		const bool bPitchValid = bRowValid && mip.SlicePitch == rowBytes * rows;
		const bool bLayoutValid = bMipExtentValid && bPitchValid;
		const bool bInvalidMip = !bLayoutValid || mip.SlicePitch > remaining;
		if (bInvalidMip)
		{
			return false;
		}

		remaining -= mip.SlicePitch;
	}

	const bool bValid = remaining == 0;
	return bValid;
}
