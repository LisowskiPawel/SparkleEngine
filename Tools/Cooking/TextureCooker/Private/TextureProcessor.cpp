// Preserve the supplied texture subresources. Only packed scalar maps need separate planes.

#include "TextureCookStages.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cmath>
#include <format>
#include <span>
#include <utility>

using namespace DirectX;

void CheckTextureOperation(HRESULT result, std::string_view operation)
{
	const bool bResultFailed = FAILED(result);
	if (bResultFailed)
	{
		const auto message = std::format("Texture {} failed (HRESULT {:#010x}).", operation, static_cast<std::uint32_t>(result));
		throw Diagnostics::Error(message);
	}
}

// The RHI has no 16-bit UNORM or single-channel UNORM texture format.
static ScratchImage ReadFloatPixels(ScratchImage source, bool bSrgb)
{
	const TexMetadata& metadata = source.GetMetadata();
	constexpr auto format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	const bool bFormatMatches = metadata.format == format;
	if (bFormatMatches)
	{
		return source;
	}

	ScratchImage pixels;
	const bool bIsCompressed = IsCompressed(metadata.format);
	if (bIsCompressed)
	{
		const auto images = source.GetImages();
		const auto imageCount = source.GetImageCount();
		const auto decompressResult = Decompress(images, imageCount, metadata, format, pixels);
		CheckTextureOperation(decompressResult, "decode packed texture");
	}
	else
	{
		const auto flags = bSrgb ? static_cast<TEX_FILTER_FLAGS>(TEX_FILTER_FORCE_NON_WIC | TEX_FILTER_SRGB_IN) : TEX_FILTER_FORCE_NON_WIC;
		const auto images = source.GetImages();
		const auto imageCount = source.GetImageCount();
		const auto result = Convert(images, imageCount, metadata, format, flags, TEX_THRESHOLD_DEFAULT, pixels);
		CheckTextureOperation(result, "read source components");
	}

	return pixels;
}

ScratchImage ProcessTexture(const TextureCookPolicy& policy, ScratchImage source)
{
	const DXGI_FORMAT format = MakeLinear(source.GetMetadata().format);
	const bool bScalar = format == DXGI_FORMAT_R8_UNORM || format == DXGI_FORMAT_R16_UNORM;
	const bool bFloat = format == DXGI_FORMAT_R32G32B32A32_FLOAT || format == DXGI_FORMAT_R16G16B16A16_FLOAT;
	const bool bExtract = policy.channelMask != TextureChannelMask::Rgba;

	const bool bBc4 = format == DXGI_FORMAT_BC4_UNORM || format == DXGI_FORMAT_BC4_SNORM;
	const bool bSingleComponent = bScalar || bBc4;
	const bool bUnsupportedCompression = format == DXGI_FORMAT_BC5_SNORM || format == DXGI_FORMAT_BC6H_UF16;
	const bool bUnsupportedNormal = bSingleComponent || bUnsupportedCompression;
	const bool bNormalMap = policy.textureGroup == TextureGroup::NormalMap && bUnsupportedNormal;
	if (bNormalMap)
	{
		throw Diagnostics::Error("Normal maps require RGB data or unsigned BC5.");
	}

	const DXGI_FORMAT output = policy.IsSrgb() ? MakeSRGB(format) : format;
	const bool bNeedsConversion = bScalar || format == DXGI_FORMAT_R16G16B16A16_UNORM;
	const bool bExpand = bNeedsConversion || bExtract;
	const bool bSkipConversion = !bExpand && !bFloat;
	if (bSkipConversion)
	{
		const bool bMissingSrgb = policy.IsSrgb() && !IsSRGB(output);
		const bool bConversionFailed = bMissingSrgb || !source.OverrideFormat(output);
		if (bConversionFailed)
		{
			throw Diagnostics::Error("Cannot represent the requested color space in the source format.");
		}

		return source;
	}

	source.OverrideFormat(format);
	auto pixels = ReadFloatPixels(std::move(source), policy.IsSrgb() && !bFloat);

	const auto* images = pixels.GetImages();
	const auto imageCount = pixels.GetImageCount();
	for (const Image& image : std::span(images, imageCount))
	{
		for (std::size_t row = 0; row < image.height; ++row)
		{
			const auto* rgba = reinterpret_cast<const float*>(image.pixels + row * image.rowPitch);
			for (float value : std::span(rgba, image.width * 4))
			{
				const bool bFiniteValue = std::isfinite(value);
				if (!bFiniteValue)
				{
					throw Diagnostics::Error("Texture contains non-finite pixel data.");
				}
			}
		}
	}

	if (bExtract)
	{
		auto processTexture = UnpackTextureChannel(pixels, policy.channelMask);
		return processTexture;
	}

	return pixels;
}
