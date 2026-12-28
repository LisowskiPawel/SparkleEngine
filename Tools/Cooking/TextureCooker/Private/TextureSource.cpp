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
	const auto result = image.Initialize2D(format, width, height, 1, 1);
	CheckTextureOperation(result, "allocate decoded image");

	const auto pixelsSize = image.GetPixelsSize();
	const auto destinationPixels = image.GetPixels();
	std::memcpy(destinationPixels, pixels, pixelsSize);
	return image;
}

static ScratchImage DecodeExr(std::span<const std::uint8_t> bytes)
{
	int width = 0;
	int height = 0;
	float* decoded = nullptr;
	const char* message = nullptr;
	auto* const bytesData = bytes.data();
	const auto byteCount = bytes.size();
	const int result = LoadEXRFromMemory(&decoded, &width, &height, bytesData, byteCount, &message);
	const std::unique_ptr<const char, decltype(&FreeEXRErrorMessage)> error(message, &FreeEXRErrorMessage);
	const std::unique_ptr<float, decltype(&std::free)> pixels(decoded, &std::free);

	const bool bResultDiffers = result != TINYEXR_SUCCESS;
	if (bResultDiffers)
	{
		throw Diagnostics::Error(std::string("Unable to decode EXR source: ") + (error ? error.get() : "unsupported layout"));
	}

	const auto pixelsPointer = pixels.get();
	auto decodeExr = CopyDecodedImage(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, pixelsPointer);
	return decodeExr;
}

static ScratchImage DecodeRaster(std::span<const std::uint8_t> bytes)
{
	int width = 0;
	int height = 0;
	int channels = 0;
	const int byteCount = static_cast<int>(bytes.size());
	auto* const bytesData = bytes.data();
	const bool bSixteenBit = stbi_is_16_bit_from_memory(bytesData, byteCount) != 0;

	void* decoded = nullptr;
	if (bSixteenBit)
	{
		auto* const bytesData = bytes.data();
		decoded = stbi_load_16_from_memory(bytesData, byteCount, &width, &height, &channels, STBI_rgb_alpha);
	}
	else
	{
		auto* const bytesData = bytes.data();
		decoded = stbi_load_from_memory(bytesData, byteCount, &width, &height, &channels, STBI_rgb_alpha);
	}

	const std::unique_ptr<void, decltype(&stbi_image_free)> pixels(decoded, &stbi_image_free);
	const bool bHasPixels = static_cast<bool>(pixels);
	if (!bHasPixels)
	{
		throw Diagnostics::Error(std::string("Unable to decode raster source: ") + stbi_failure_reason());
	}

	const auto pixelsPointer = pixels.get();
	auto decodeRaster = CopyDecodedImage(bSixteenBit ? DXGI_FORMAT_R16G16B16A16_UNORM : DXGI_FORMAT_R8G8B8A8_UNORM, width, height, pixelsPointer);
	return decodeRaster;
}

static ScratchImage DecodeTextureSource(const std::filesystem::path& path)
{
	const Files::MappedFile source(path, MaximumSourceBytes);
	const auto bytes = source.GetBytes();
	const auto extension = Paths::GetLowercaseExtension(path);

	const bool bExtensionMatches = extension == L".exr";
	if (bExtensionMatches)
	{
		auto decodeTextureSource = DecodeExr(bytes);
		return decodeTextureSource;
	}

	ScratchImage image;
	const bool bIsExtensionMatches = extension == L".dds";
	if (bIsExtensionMatches)
	{
		auto* const bytesData = bytes.data();
		const auto byteCount = bytes.size();
		const auto result = LoadFromDDSMemory(bytesData, byteCount, DDS_FLAGS_NONE, nullptr, image);
		CheckTextureOperation(result, "decode DDS source");
		return image;
	}

	const bool bHdrImage = extension == L".hdr" || extension == L".hdri";
	if (bHdrImage)
	{
		auto* const bytesData = bytes.data();
		const auto byteCount = bytes.size();
		const auto result = LoadFromHDRMemory(bytesData, byteCount, nullptr, image);
		CheckTextureOperation(result, "decode HDR source");
		return image;
	}

	const bool bJpeg = extension == L".jpg" || extension == L".jpeg";
	const bool bJpegOrPng = bJpeg || extension == L".png";
	const bool bStandardImage = bJpegOrPng || extension == L".tga";
	if (bStandardImage)
	{
		auto decodeTextureSource = DecodeRaster(bytes);
		return decodeTextureSource;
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
	const bool bExtentInRange = bDimensionsInRange && bHeightInRange;
	const bool bSizeInRange = bExtentInRange && bLayersInRange;
	const bool bTexture2D = metadata.dimension == TEX_DIMENSION_TEXTURE2D && metadata.depth == 1;
	const bool bInvalidTexture = !bSizeInRange || !bTexture2D;
	if (bInvalidTexture)
	{
		throw Diagnostics::Error("Texture metadata exceeds supported 2D/array dimensions.");
	}

	const bool bInvalidFaces = metadata.arraySize != 6 || metadata.width != metadata.height;
	const bool bInvalidCubemap = metadata.IsCubemap() && bInvalidFaces;
	if (bInvalidCubemap)
	{
		throw Diagnostics::Error("A texture cube must contain exactly six square faces.");
	}

	const bool bIsCubemapDiffers = metadata.IsCubemap() != (policy.dimension == TextureDimension::TextureCube);
	if (bIsCubemapDiffers)
	{
		throw Diagnostics::Error("Texture request dimension does not match its source container.");
	}

	const bool bInvalidMipCount = metadata.mipLevels == 0 || metadata.mipLevels > std::bit_width(std::max(metadata.width, metadata.height));
	if (bInvalidMipCount)
	{
		throw Diagnostics::Error("Source mip count exceeds its complete 2D chain.");
	}

	const bool bIsSupportedFormat = IsSupportedFormat(metadata.format);
	if (!bIsSupportedFormat)
	{
		throw Diagnostics::Error("Unsupported source texture encoding.");
	}
}

ScratchImage LoadTextureSource(const TextureCookRequest& request)
{
	ScratchImage image = DecodeTextureSource(request.SourcePath);
	const auto& metadata = image.GetMetadata();
	ValidateTextureSource(metadata, request.Policy);
	return image;
}
