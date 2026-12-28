// A texture as the GPU holds it.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>
#include <filesystem>

class DynamicRhi;
class RhiCommandList;
struct RhiTextureUploadDesc;

struct GpuTexture final
{
	RhiOwnedResourceHandle Resource = {};
	RhiResourceViewHandle ShaderResourceView = {};
	std::uint32_t Width = 0;
	std::uint32_t Height = 0;
	std::uint32_t ArraySize = 0;
	RhiTextureDimension Dimension = RhiTextureDimension::Texture2D;
	PixelFormat Format = PixelFormat::Unknown;
	std::uint64_t EstimatedByteSize = 0;

	constexpr explicit operator bool() const noexcept
	{
		const bool bMatches = Resource && ShaderResourceView;
		return bMatches;
	}
};

// Records the upload of the pixels; the texture is usable once that work has completed.
GpuTexture CreateGpuTexture(DynamicRhi& dynamicRhi, RhiCommandList& commandList, const std::filesystem::path& name, const RhiTextureUploadDesc& pixels);

// The GPU may still be reading the texture: its memory is freed only after that.
void ReleaseGpuTexture(DynamicRhi& dynamicRhi, GpuTexture& texture) noexcept;
