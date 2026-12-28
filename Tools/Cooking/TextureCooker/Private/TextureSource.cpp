// Loads a source texture file into pixels the cooker can process.

#include "TextureCookStages.h"

#include "Assets/Public/Textures/CookedTextureAsset.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Paths/PathUtils.h"

#include <stb_image.h>
#include <tinyexr.h>

#include <algorithm>
#include <bit>
#include <memory>
#include <span>
#include <string>

using namespace DirectX;

static constexpr std::size_t MaximumSourceBytes = 128ull * 1024ull * 1024ull;

static ScratchImage CopyDecodedImage(DXGI_FORMAT format, int width, int height, const void* pixels)
{
	ScratchImage image;
	CheckTextureOperation(image.Initialize2D(format, width, height, 1, 1), "allocate decoded image");
	std::memcpy(image.GetPixels(), pixels, image.GetPixelsSize());
	return image;
}

static ScratchImage DecodeExr(std::span<const std::uint8_t> bytes)
{
	int width = 0;
	int height = 0;
	float* decoded = nullptr;
	const char* message = nullptr;
	const int result = LoadEXRFromMemory(&decoded, &width, &height, bytes.data(), bytes.size(), &message);
	const std::unique_ptr<const char, decltype(&FreeEXRErrorMessage)> error(message, &FreeEXRErrorMessage);
	const std::unique_ptr<float, decltype(&std::free)> pixels(decoded, &std::free);
	if (result != TINYEXR_SUCCESS)
	{
		throw Diagnostics::Error(std::string("Unable to decode EXR source: ") + (error ? error.get() : "unsupported layout"));
	}
	return CopyDecodedImage(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, pixels.get());
}

static ScratchImage DecodeRaster(std::span<const std::uint8_t> bytes)
{
	int width = 0;
	int height = 0;
	int channels = 0;
	const int byteCount = static_cast<int>(bytes.size());
	const bool bSixteenBit = stbi_is_16_bit_from_memory(bytes.data(), byteCount) != 0;
	void* decoded = nullptr;
	if (bSixteenBit)
	{
		decoded = stbi_load_16_from_memory(bytes.data(), byteCount, &width, &height, &channels, STBI_rgb_alpha);
	}
	else
	{
		decoded = stbi_load_from_memory(bytes.data(), byteCount, &width, &height, &channels, STBI_rgb_alpha);
	}
	const std::unique_ptr<void, decltype(&stbi_image_free)> pixels(decoded, &stbi_image_free);
	if (!pixels)
	{
		throw Diagnostics::Error(std::string("Unable to decode raster source: ") + stbi_failure_reason());
	}
	return CopyDecodedImage(bSixteenBit ? DXGI_FORMAT_R16G16B16A16_UNORM : DXGI_FORMAT_R8G8B8A8_UNORM, width, height, pixels.get());
}

static ScratchImage DecodeTextureSource(const std::filesystem::path& path)
{
	const Files::MappedFile source(path, MaximumSourceBytes);
	const auto bytes = source.GetBytes();
	const auto extension = Paths::GetLowercaseExtension(path);
	if (extension == L".exr")
	{
		return DecodeExr(bytes);
	}

	ScratchImage image;
	if (extension == L".dds")
	{
		CheckTextureOperation(LoadFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, nullptr, image), "decode DDS source");
		return image;
	}
	if (extension == L".hdr" || extension == L".hdri")
	{
		CheckTextureOperation(LoadFromHDRMemory(bytes.data(), bytes.size(), nullptr, image), "decode HDR source");
		return image;
	}
	const bool bJpeg = extension == L".jpg" || extension == L".jpeg";
	if (bJpeg || extension == L".png" || extension == L".tga")
	{
		return DecodeRaster(bytes);
	}
	throw Diagnostics::Error("Unsupported source texture extension.");
}

static bool IsSupportedFormat(DXGI_FORMAT format)
{
	switch (MakeLinear(format))
	{
		case DXGI_FORMAT_R8_UNORM:
		case DXGI_FORMAT_R16_UNORM:
		case DXGI_FORMAT_R8G8B8A8_UNORM:
		case DXGI_FORMAT_B8G8R8A8_UNORM:
		case DXGI_FORMAT_R16G16B16A16_UNORM:
		case DXGI_FORMAT_R16G16B16A16_FLOAT:
		case DXGI_FORMAT_R32G32B32A32_FLOAT:
		case DXGI_FORMAT_BC1_UNORM:
		case DXGI_FORMAT_BC2_UNORM:
		case DXGI_FORMAT_BC3_UNORM:
		case DXGI_FORMAT_BC4_UNORM:
		case DXGI_FORMAT_BC4_SNORM:
		case DXGI_FORMAT_BC5_UNORM:
		case DXGI_FORMAT_BC5_SNORM:
		case DXGI_FORMAT_BC6H_UF16:
		case DXGI_FORMAT_BC7_UNORM:
			return true;
		default:
			return false;
	}
}

static void ValidateTextureSource(const TexMetadata& metadata, const TextureCookPolicy& policy)
{
	const bool bDimensionsInRange = metadata.width > 0 && metadata.width <= kMaximumCookedTextureDimension;
	const bool bHeightInRange = metadata.height > 0 && metadata.height <= kMaximumCookedTextureDimension;
	const bool bLayersInRange = metadata.arraySize > 0 && metadata.arraySize <= kMaximumCookedTextureArraySize;
	if (!bDimensionsInRange || !bHeightInRange || !bLayersInRange || metadata.dimension != TEX_DIMENSION_TEXTURE2D || metadata.depth != 1)
	{
		throw Diagnostics::Error("Texture metadata exceeds supported 2D/array dimensions.");
	}
	if (metadata.IsCubemap() && (metadata.arraySize != 6 || metadata.width != metadata.height))
	{
		throw Diagnostics::Error("A texture cube must contain exactly six square faces.");
	}
	if (metadata.IsCubemap() != (policy.dimension == TextureDimension::TextureCube))
	{
		throw Diagnostics::Error("Texture request dimension does not match its source container.");
	}
	if (metadata.mipLevels == 0 || metadata.mipLevels > std::bit_width(std::max(metadata.width, metadata.height)))
	{
		throw Diagnostics::Error("Source mip count exceeds its complete 2D chain.");
	}

	if (!IsSupportedFormat(metadata.format))
	{
		throw Diagnostics::Error("Unsupported source texture encoding.");
	}
}

ScratchImage LoadTextureSource(const TextureCookRequest& request)
{
	ScratchImage image = DecodeTextureSource(request.sourcePath);
	ValidateTextureSource(image.GetMetadata(), request.policy);
	return image;
}

bool HasAlphaCutout(const std::filesystem::path& sourcePath, float cutoff)
{
	ScratchImage image = DecodeTextureSource(sourcePath);
	if (IsCompressed(image.GetMetadata().format))
	{
		ScratchImage decompressed;
		CheckTextureOperation(Decompress(*image.GetImage(0, 0, 0), DXGI_FORMAT_UNKNOWN, decompressed), "decompress alpha");
		image = std::move(decompressed);
	}

	bool bHasSolidTexel = false;
	bool bHasClippedTexel = false;
	const auto inspectRow = [&](const XMVECTOR* pixels, std::size_t width, std::size_t)
	{
		for (const XMVECTOR& pixel : std::span(pixels, width))
		{
			const bool bSolid = XMVectorGetW(pixel) >= cutoff;
			bHasSolidTexel |= bSolid;
			bHasClippedTexel |= !bSolid;
		}
	};
	CheckTextureOperation(EvaluateImage(*image.GetImage(0, 0, 0), inspectRow), "read alpha");
	return bHasSolidTexel && bHasClippedTexel;
}
