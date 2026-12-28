// Turns a cooked texture file into pixels ready for upload and rejects malformed files.

#include "Textures/CookedTextureDecoding.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "Assets/Public/Textures/CookedTextureAsset.h"

#include <format>
#include <span>
#include <utility>

static PixelFormat AdmitHeader(const CookedTextureAssetHeader& header, const std::filesystem::path& path)
{
	const std::uint16_t layers = header.GetArraySize();
	const bool bExtentInRange = header.Width <= kMaximumCookedTextureDimension && header.Height <= kMaximumCookedTextureDimension;
	const auto dimension = header.GetDimension();
	const bool bLayerLayout = layers <= kMaximumCookedTextureArraySize && header.PackedLayout == PackCookedTextureLayout(dimension, layers);
	const bool bInvalidHeader = !header.HasExpectedMagic() || !bExtentInRange;
	const bool bIsInvalidHeader = bInvalidHeader || !bLayerLayout;
	if (bIsInvalidHeader)
	{
		const auto pathText = path.string();
		const std::string message = std::format("Cooked texture '{}' has an invalid header.", pathText);
		throw Diagnostics::Error(message);
	}

	const PixelFormat format = PixelFormatFromSerializedTextureFormat(header.Format);
	const TextureFormatIntent intent = IsSrgbPixelFormat(format) ? TextureFormatIntent::ColorSrgb : TextureFormatIntent::DataLinear;
	const bool bFormatIntentDiffers = header.FormatIntent != static_cast<std::uint32_t>(intent);
	if (bFormatIntentDiffers)
	{
		const auto pathText = path.string();
		const std::string message = std::format("Cooked texture '{}' has a format intent that contradicts its pixel format.", pathText);
		throw Diagnostics::Error(message);
	}

	return format;
}

std::vector<std::uint8_t> ReadCookedTextureFile(const std::filesystem::path& path, std::uint64_t maximumBytes)
{
	const Files::DirectoryReadLock textureDirectory(path.parent_path());
	const Files::MappedFile file(path, maximumBytes);
	const std::span<const std::uint8_t> bytes = file.GetBytes();
	std::vector<std::uint8_t> cookedTextureFile = {bytes.begin(), bytes.end()};
	return cookedTextureFile;
}

RhiTextureUploadDesc DecodeCookedTexture(const std::filesystem::path& path, std::vector<std::uint8_t> bytes)
{
	Files::BinarySpanReader reader(bytes);
	const auto header = reader.Read<CookedTextureAssetHeader>();
	const PixelFormat format = AdmitHeader(header, path);
	const std::size_t subresourceCount = static_cast<std::size_t>(header.MipCount) * header.GetArraySize();
	const std::span<const std::uint8_t> mipHeaderBytes = reader.ReadArrayBytes(subresourceCount, sizeof(CookedTextureMipHeader));
	Files::BinarySpanReader mips(mipHeaderBytes);
	const std::size_t payloadBytes = reader.GetRemainingByteCount();

	RhiTextureUploadDesc upload{
		.Width = header.Width,
		.Height = header.Height,
		.ArraySize = header.GetArraySize(),
		.MipCount = static_cast<std::uint16_t>(header.MipCount),
		.Dimension = header.GetDimension(),
		.Format = format,
		.PayloadOffset = bytes.size() - payloadBytes};
	upload.Subresources.reserve(subresourceCount);
	for (std::size_t index = 0; index < subresourceCount; ++index)
	{
		const auto mip = mips.Read<CookedTextureMipHeader>();
		const bool bInvalidMip = mip.Reserved != 0 || mip.DataSize != mip.SlicePitch;
		if (bInvalidMip)
		{
			const auto pathText = path.string();
			const std::string message = std::format("Cooked texture '{}' has an invalid subresource header.", pathText);
			throw Diagnostics::Error(message);
		}

		upload.Subresources.push_back({mip.Width, mip.Height, mip.RowPitch, mip.SlicePitch});
	}

	upload.Bytes = std::move(bytes);
	const bool bUploadValid = upload.IsValid();
	if (!bUploadValid)
	{
		const auto pathText = path.string();
		const std::string message = std::format("Cooked texture '{}' has an invalid upload layout or payload length.", pathText);
		throw Diagnostics::Error(message);
	}

	return upload;
}
