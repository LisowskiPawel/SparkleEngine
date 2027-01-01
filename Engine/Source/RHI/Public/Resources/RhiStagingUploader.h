// Copies buffer and texture contents from the CPU into GPU memory through staging buffers.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

class GpuMemoryAllocator;
class RhiCommandList;
struct GpuAllocationRecord;

struct RhiTextureMipUploadData
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	std::uint32_t RowPitch = 0;
	std::uint32_t SlicePitch = 0;
};

struct RhiTextureUploadDesc
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	std::uint16_t ArraySize = 1;
	std::uint16_t MipCount = 0;
	RhiTextureDimension Dimension = RhiTextureDimension::Texture2D;
	PixelFormat Format = PixelFormat::Unknown;

	// Subresources are in array-layer order, with all mips of one layer contiguous.
	std::vector<RhiTextureMipUploadData> Subresources;
	std::vector<std::uint8_t> Bytes;
	std::size_t PayloadOffset = 0;

	std::uint32_t GetSubresourceCount() const noexcept
	{
		const std::uint32_t subresourceCount = static_cast<std::uint32_t>(Subresources.size());
		return subresourceCount;
	}

	std::span<const std::uint8_t> GetPayload() const noexcept
	{
		auto payload = std::span(Bytes).subspan(PayloadOffset);
		return payload;
	}

	bool IsCube() const noexcept
	{
		const bool bCube = Dimension == RhiTextureDimension::TextureCube;
		return bCube;
	}

	SPARKLE_RHI_API bool IsValid() const noexcept;
};

class SPARKLE_RHI_API RhiStagingUploader
{
public:
	explicit RhiStagingUploader(GpuMemoryAllocator& memoryAllocator) noexcept;
	virtual ~RhiStagingUploader() noexcept;
	RhiStagingUploader(const RhiStagingUploader&) = delete;
	RhiStagingUploader& operator=(const RhiStagingUploader&) = delete;
	RhiStagingUploader(RhiStagingUploader&&) = delete;
	RhiStagingUploader& operator=(RhiStagingUploader&&) = delete;

	// Both record the copy on a coordinator list and return false when the destination does not fit the data or staging
	// memory cannot be had. A copy queue leaves the destination in the common state instead of finalState.
	bool UploadBuffer(RhiCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, RhiResourceState finalState, std::wstring_view debugName);
	bool UploadTexture(RhiCommandList& commandList, RhiOwnedResourceHandle destination, const RhiTextureUploadDesc& textureUpload, RhiResourceState finalState, std::wstring_view debugName);

protected:
	GpuMemoryAllocator& m_memoryAllocator;

private:
	void RetireStaging(RhiCommandList& commandList, const GpuAllocationRecord& destination, std::unique_ptr<GpuAllocationRecord> staging) noexcept;

	// Zero when the destination is not a buffer.
	virtual std::uint64_t GetBufferCapacity(const GpuAllocationRecord& destination) const noexcept = 0;
	virtual void RecordBufferUpload(
		RhiCommandList& commandList,
		const GpuAllocationRecord& destination,
		const GpuAllocationRecord& staging,
		std::uint64_t sizeInBytes,
		RhiResourceState finalState) noexcept = 0;

	// Zero when the destination is not a texture that can take the upload.
	virtual std::uint64_t GetTextureStagingSize(const GpuAllocationRecord& destination, const RhiTextureUploadDesc& textureUpload) const noexcept = 0;

	// Also lays the texels out in the staging buffer the way the native copy requires.
	virtual bool RecordTextureUpload(
		RhiCommandList& commandList,
		const GpuAllocationRecord& destination,
		const GpuAllocationRecord& staging,
		const RhiTextureUploadDesc& textureUpload,
		RhiResourceState finalState) = 0;
};
