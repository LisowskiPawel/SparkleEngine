// Turns a cooked texture file into pixels ready for upload and rejects malformed files.

#include "Textures/CookedTextureLoader.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "RHI/Public/Textures/CookedTextureAsset.h"

#include <algorithm>
#include <bit>
#include <format>
#include <limits>
#include <span>
#include <string>
#include <system_error>
#include <utility>

static PixelFormat AdmitHeader(const CookedTextureAssetHeader& header, const std::filesystem::path& path)
{
	const bool bExtentInRange = header.width != 0 && header.height != 0 && header.width <= kMaximumCookedTextureDimension && header.height <= kMaximumCookedTextureDimension;
	const std::uint16_t layers = header.GetArraySize();
	const RhiTextureDimension dimension = header.GetDimension();
	const bool bLayerLayout = layers != 0 && layers <= kMaximumCookedTextureArraySize && header.packedLayout == PackCookedTextureLayout(dimension, layers);
	const bool bValidMipCount = header.mipCount != 0 && header.mipCount <= std::bit_width(std::max(header.width, header.height));
	if (!header.HasExpectedMagic() || !bExtentInRange || !bLayerLayout || !bValidMipCount)
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid header.", path.string()));
	}
	const PixelFormat format = PixelFormatFromSerializedTextureFormat(header.format);
	const TextureFormatIntent intent = IsSrgbPixelFormat(format) ? TextureFormatIntent::ColorSrgb : TextureFormatIntent::DataLinear;
	if (header.formatIntent != static_cast<std::uint32_t>(intent))
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' has a format intent that contradicts its pixel format.", path.string()));
	}
	return format;
}

static std::size_t CalculateMaximumCookedTextureFileBytes(std::uint64_t maximumDecodedBytes) noexcept
{
	constexpr std::size_t maximumHeaders = sizeof(CookedTextureAssetHeader) + sizeof(CookedTextureMipHeader) * kMaximumCookedTextureMipCount * kMaximumCookedTextureArraySize;
	constexpr std::size_t maximumPayload = (std::numeric_limits<std::size_t>::max)() - maximumHeaders;
	return static_cast<std::size_t>(std::min<std::uint64_t>(maximumDecodedBytes, maximumPayload)) + maximumHeaders;
}

std::uint64_t GetCookedTextureDecodeReservation(const std::filesystem::path& texturePath, std::uint64_t maximumDecodedBytes)
{
	std::error_code error;
	const std::uintmax_t fileBytes = std::filesystem::file_size(texturePath, error);
	if (error)
	{
		throw Diagnostics::Error(std::format("Could not measure cooked texture '{}': {}", texturePath.string(), error.message()));
	}
	if (fileBytes == 0 || fileBytes > CalculateMaximumCookedTextureFileBytes(maximumDecodedBytes))
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' exceeds the {}-byte texture decode allowance or is empty.", texturePath.string(), maximumDecodedBytes));
	}
	// This is a size bound, not a content identity; the guarded read and decode enforce it again.
	return std::min<std::uint64_t>(fileBytes, maximumDecodedBytes);
}

std::vector<std::uint8_t> ReadCookedTexturePayload(const std::filesystem::path& resolvedPath, std::uint64_t maximumDecodedBytes)
{
	const Files::DirectoryReadLock publication(resolvedPath.parent_path());
	const std::size_t maximumFileBytes = CalculateMaximumCookedTextureFileBytes(maximumDecodedBytes);
	const Files::MappedFile file(resolvedPath, maximumFileBytes);
	const std::span<const std::uint8_t> bytes = file.GetBytes();
	return {bytes.begin(), bytes.end()};
}

RhiTextureUploadDesc DecodeCookedTexture(const std::filesystem::path& resolvedPath, std::vector<std::uint8_t> bytes, std::uint64_t maximumDecodedBytes)
{
	Files::BinarySpanReader reader(bytes);
	const auto header = reader.Read<CookedTextureAssetHeader>();
	const PixelFormat format = AdmitHeader(header, resolvedPath);
	const std::size_t subresourceCount = static_cast<std::size_t>(header.mipCount) * header.GetArraySize();
	const std::span<const std::uint8_t> mipHeaderBytes = reader.ReadArrayBytes(subresourceCount, sizeof(CookedTextureMipHeader));
	Files::BinarySpanReader mips(mipHeaderBytes);
	const std::size_t payloadBytes = reader.GetRemainingByteCount();
	if (payloadBytes > maximumDecodedBytes)
	{
		throw Diagnostics::Error(std::format("Cooked texture asset '{}' exceeds its decoded-byte reservation.", resolvedPath.string()));
	}

	RhiTextureUploadDesc upload{
		.Width = header.width,
		.Height = header.height,
		.ArraySize = header.GetArraySize(),
		.MipCount = static_cast<std::uint16_t>(header.mipCount),
		.Dimension = header.GetDimension(),
		.Format = format,
		.PayloadOffset = bytes.size() - payloadBytes
	};
	upload.Subresources.reserve(subresourceCount);
	for (std::size_t index = 0; index < subresourceCount; ++index)
	{
		const auto mip = mips.Read<CookedTextureMipHeader>();
		if (mip.reserved != 0 || mip.dataSize != mip.slicePitch)
		{
			throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid subresource header.", resolvedPath.string()));
		}
		upload.Subresources.push_back({mip.width, mip.height, mip.rowPitch, mip.slicePitch});
	}
	upload.Bytes = std::move(bytes);
	if (!upload.IsValid())
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid upload layout or payload length.", resolvedPath.string()));
	}
	return upload;
}
