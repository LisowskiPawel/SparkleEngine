#include "PCH.h"

#include "Resources/RhiTextureUpload.h"

#include <algorithm>
#include <bit>

bool RhiTextureUploadDesc::IsValid() const noexcept
{
	const bool bExtentValid = Width != 0 && Height != 0 && ArraySize != 0;
	const bool bDimensionValid = Dimension == TextureResourceDimension::Texture2D || (IsCube() && ArraySize == 6 && Width == Height);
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
