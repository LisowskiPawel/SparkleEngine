// Names the pixel formats that the engine uses on every API.

#include "PCH.h"

#include "Formats/PixelFormatLayout.h"

namespace PixelFormatLayout
{
	enum class PixelAspect : std::uint8_t
	{
		None,
		Color,
		Depth,
	};

	struct PixelFormatInfo final
	{
		PixelFormat Format = PixelFormat::Unknown;
		const char* Name = "Unknown";
		std::uint8_t BytesPerBlock = 0;
		std::uint8_t BlockExtent = 1;
		PixelAspect Aspect = PixelAspect::Color;
		PixelFormat Linear = PixelFormat::Unknown;
	};

	static constexpr std::uint8_t BlockCompressedExtent = 4;

	static constexpr auto PixelFormats = []
	{
		using enum PixelFormat;
		constexpr PixelFormatInfo formats[]{
			{R32G32B32A32_Float, "R32G32B32A32_Float", 16},
			{R16G16B16A16_Float, "R16G16B16A16_Float", 8},
			{R8G8B8A8_UNorm, "R8G8B8A8_UNorm", 4},
			{R8G8B8A8_UNorm_Srgb, "R8G8B8A8_UNorm_Srgb", 4, 1, PixelAspect::Color, R8G8B8A8_UNorm},
			{R16G16_Float, "R16G16_Float", 4},
			{D32_Float, "D32_Float", 4, 1, PixelAspect::Depth},
			{R32_Float, "R32_Float", 4},
			{R32_UInt, "R32_UInt", 4},
			{R8_UNorm, "R8_UNorm", 1},
			{BC1_UNorm, "BC1_UNorm", 8, BlockCompressedExtent},
			{BC1_UNorm_Srgb, "BC1_UNorm_Srgb", 8, BlockCompressedExtent, PixelAspect::Color, BC1_UNorm},
			{BC2_UNorm, "BC2_UNorm", 16, BlockCompressedExtent},
			{BC2_UNorm_Srgb, "BC2_UNorm_Srgb", 16, BlockCompressedExtent, PixelAspect::Color, BC2_UNorm},
			{BC3_UNorm, "BC3_UNorm", 16, BlockCompressedExtent},
			{BC3_UNorm_Srgb, "BC3_UNorm_Srgb", 16, BlockCompressedExtent, PixelAspect::Color, BC3_UNorm},
			{BC4_UNorm, "BC4_UNorm", 8, BlockCompressedExtent},
			{BC4_SNorm, "BC4_SNorm", 8, BlockCompressedExtent},
			{BC5_UNorm, "BC5_UNorm", 16, BlockCompressedExtent},
			{BC5_SNorm, "BC5_SNorm", 16, BlockCompressedExtent},
			{B8G8R8A8_UNorm, "B8G8R8A8_UNorm", 4},
			{B8G8R8A8_UNorm_Srgb, "B8G8R8A8_UNorm_Srgb", 4, 1, PixelAspect::Color, B8G8R8A8_UNorm},
			{BC6H_UF16, "BC6H_UF16", 16, BlockCompressedExtent},
			{BC7_UNorm, "BC7_UNorm", 16, BlockCompressedExtent},
			{BC7_UNorm_Srgb, "BC7_UNorm_Srgb", 16, BlockCompressedExtent, PixelAspect::Color, BC7_UNorm},
		};

		constexpr auto last = std::ranges::max(formats, {}, &PixelFormatInfo::Format);
		std::array<PixelFormatInfo, static_cast<std::size_t>(last.Format) + 1> table;
		table.fill({.Aspect = PixelAspect::None});
		for (const auto& format : formats)
		{
			table[static_cast<std::size_t>(format.Format)] = format;
		}

		return table;
	}();

	static constexpr const PixelFormatInfo& DescribePixelFormat(std::uint32_t value) noexcept
	{
		auto& describePixelFormat = value < PixelFormats.size() ? PixelFormats[value] : PixelFormats.front();
		return describePixelFormat;
	}
}

using namespace PixelFormatLayout;

const char* PixelFormatName(PixelFormat format) noexcept
{
	const char* pixelFormatName = DescribePixelFormat(static_cast<std::uint32_t>(format)).Name;
	return pixelFormatName;
}

bool IsColorAttachmentPixelFormat(PixelFormat format) noexcept
{
	const auto& info = DescribePixelFormat(static_cast<std::uint32_t>(format));
	const bool bColorAttachmentPixelFormat = info.Aspect == PixelAspect::Color && info.BlockExtent == 1;
	return bColorAttachmentPixelFormat;
}

bool PixelFormatHasColorAspect(PixelFormat format) noexcept
{
	const bool bPixelFormatHasColorAspect = DescribePixelFormat(static_cast<std::uint32_t>(format)).Aspect == PixelAspect::Color;
	return bPixelFormatHasColorAspect;
}

bool IsDepthStencilPixelFormat(PixelFormat format) noexcept
{
	const bool bDepthStencilPixelFormat = DescribePixelFormat(static_cast<std::uint32_t>(format)).Aspect == PixelAspect::Depth;
	return bDepthStencilPixelFormat;
}

bool IsSrgbPixelFormat(PixelFormat format) noexcept
{
	const bool bSrgbPixelFormat = DescribePixelFormat(static_cast<std::uint32_t>(format)).Linear != PixelFormat::Unknown;
	return bSrgbPixelFormat;
}

PixelFormat PixelFormatToLinear(PixelFormat format) noexcept
{
	const auto linear = DescribePixelFormat(static_cast<std::uint32_t>(format)).Linear;
	const auto pixelFormatToLinear = linear == PixelFormat::Unknown ? format : linear;
	return pixelFormatToLinear;
}

std::uint32_t PixelFormatBytesPerTexel(PixelFormat format) noexcept
{
	const auto& info = DescribePixelFormat(static_cast<std::uint32_t>(format));
	const auto pixelFormatBytesPerTexel = info.BlockExtent == 1 ? info.BytesPerBlock : 0;
	return pixelFormatBytesPerTexel;
}

std::uint64_t PixelFormatRowBytes(PixelFormat format, std::uint32_t width) noexcept
{
	const auto& info = DescribePixelFormat(static_cast<std::uint32_t>(format));
	const std::uint64_t texels = width;
	const auto blocks = info.BlockExtent == 1 ? texels : (texels + BlockCompressedExtent - 1) / BlockCompressedExtent;
	const auto pixelFormatRowBytes = blocks * info.BytesPerBlock;
	return pixelFormatRowBytes;
}

PixelFormat PixelFormatFromSerializedTextureFormat(std::uint32_t value) noexcept
{
	auto pixelFormatFromSerializedTextureFormat = DescribePixelFormat(value).Format;
	return pixelFormatFromSerializedTextureFormat;
}
