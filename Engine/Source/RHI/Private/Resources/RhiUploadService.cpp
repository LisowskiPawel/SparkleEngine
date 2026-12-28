// Copies buffer and texture contents from the CPU into GPU memory through staging buffers.

#include "RHI/Public/Resources/RhiUploadService.h"

#include "Formats/PixelFormatLayout.h"
#include "Memory/GpuMemoryAllocator.h"
#include "RHI/Public/Commands/RhiCommandList.h"

#include <algorithm>
#include <bit>

RhiUploadService::RhiUploadService(GpuMemoryAllocator& memoryAllocator) noexcept :
	m_memoryAllocator(memoryAllocator)
{
}

RhiUploadService::~RhiUploadService() noexcept = default;

static RhiResourceState GetSubmittedState(const RhiCommandList& commandList, RhiResourceState finalState) noexcept
{
	return commandList.GetQueueType() == RhiQueueType::Copy ? RhiResourceState::Common : finalState;
}

bool RhiUploadService::UploadBuffer(RhiCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, RhiResourceState finalState, std::wstring_view debugName)
{
	const GpuAllocationRecord* const buffer = GetGpuAllocationRecord(destination);
	if (buffer == nullptr || !commandList.IsCoordinatorRecording() || data.empty() || data.size() > GetBufferCapacity(*buffer))
	{
		return false;
	}

	const std::wstring_view stagingName = debugName.empty() ? L"BufferUpload" : debugName;
	std::unique_ptr<GpuAllocationRecord> staging = m_memoryAllocator.CreateHostBuffer(GpuHostBufferKind::Staging, data.size(), stagingName);
	if (staging == nullptr || !m_memoryAllocator.WriteBuffer(*staging, 0, data))
	{
		return false;
	}

	const RhiResourceState submittedState = GetSubmittedState(commandList, finalState);
	RecordBufferUpload(commandList, *buffer, *staging, data.size(), submittedState);
	RetireStaging(commandList, *buffer, std::move(staging));
	return true;
}

bool RhiUploadService::UploadTexture(
	RhiCommandList& commandList,
	RhiOwnedResourceHandle destination,
	const RhiTextureUploadDesc& textureUpload,
	RhiResourceState finalState,
	std::wstring_view debugName)
{
	const GpuAllocationRecord* const texture = GetGpuAllocationRecord(destination);
	if (texture == nullptr || !commandList.IsCoordinatorRecording() || !textureUpload.IsValid())
	{
		return false;
	}

	const std::uint64_t stagingSize = GetTextureStagingSize(*texture, textureUpload);
	const std::wstring_view stagingName = debugName.empty() ? L"TextureUpload" : debugName;
	std::unique_ptr<GpuAllocationRecord> staging = stagingSize != 0 ? m_memoryAllocator.CreateHostBuffer(GpuHostBufferKind::Staging, stagingSize, stagingName) : nullptr;
	const RhiResourceState submittedState = GetSubmittedState(commandList, finalState);
	if (staging == nullptr || !RecordTextureUpload(commandList, *texture, *staging, textureUpload, submittedState))
	{
		return false;
	}

	RetireStaging(commandList, *texture, std::move(staging));
	return true;
}

void RhiUploadService::RetireStaging(RhiCommandList& commandList, const GpuAllocationRecord& destination, std::unique_ptr<GpuAllocationRecord> staging) noexcept
{
	commandList.TrackResource(destination.Handle);
	commandList.TrackResource(staging->Handle);
	m_memoryAllocator.QueueDestroyResource(std::move(staging));
}

bool RhiTextureUploadDesc::IsValid() const noexcept
{
	const bool bExtentValid = Width != 0 && Height != 0 && ArraySize != 0;
	const bool bDimensionValid = Dimension == RhiTextureDimension::Texture2D || (IsCube() && ArraySize == 6 && Width == Height);
	const bool bMipCountValid = MipCount != 0 && MipCount <= std::bit_width(std::max(Width, Height));
	const bool bSubresourceCountValid = Subresources.size() == static_cast<std::size_t>(MipCount) * ArraySize;
	if (!bExtentValid || !bDimensionValid || !bMipCountValid || !bSubresourceCountValid || !PixelFormatHasColorAspect(Format) || PayloadOffset > Bytes.size())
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
		const bool bLayoutValid = bRowValid && mip.Width == width && mip.Height == height && mip.SlicePitch == rowBytes * rows;
		if (!bLayoutValid || mip.SlicePitch > remaining)
		{
			return false;
		}
		remaining -= mip.SlicePitch;
	}
	return remaining == 0;
}
