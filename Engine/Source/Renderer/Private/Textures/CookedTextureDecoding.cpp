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
	const bool bExtentInRange = header.width <= kMaximumCookedTextureDimension && header.height <= kMaximumCookedTextureDimension;
	const bool bLayerLayout = layers <= kMaximumCookedTextureArraySize && header.packedLayout == PackCookedTextureLayout(header.GetDimension(), layers);
	if (!header.HasExpectedMagic() || !bExtentInRange || !bLayerLayout)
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

std::vector<std::uint8_t> ReadCookedTextureFile(const std::filesystem::path& path, std::uint64_t maximumBytes)
{
	const Files::DirectoryReadLock textureDirectory(path.parent_path());
	const Files::MappedFile file(path, maximumBytes);
	const std::span<const std::uint8_t> bytes = file.GetBytes();
	return {bytes.begin(), bytes.end()};
}

RhiTextureUploadDesc DecodeCookedTexture(const std::filesystem::path& path, std::vector<std::uint8_t> bytes)
{
	Files::BinarySpanReader reader(bytes);
	const auto header = reader.Read<CookedTextureAssetHeader>();
	const PixelFormat format = AdmitHeader(header, path);
	const std::size_t subresourceCount = static_cast<std::size_t>(header.mipCount) * header.GetArraySize();
	const std::span<const std::uint8_t> mipHeaderBytes = reader.ReadArrayBytes(subresourceCount, sizeof(CookedTextureMipHeader));
	Files::BinarySpanReader mips(mipHeaderBytes);
	const std::size_t payloadBytes = reader.GetRemainingByteCount();

	RhiTextureUploadDesc upload{
		.Width = header.width,
		.Height = header.height,
		.ArraySize = header.GetArraySize(),
		.MipCount = static_cast<std::uint16_t>(header.mipCount),
		.Dimension = header.GetDimension(),
		.Format = format,
		.PayloadOffset = bytes.size() - payloadBytes};
	upload.Subresources.reserve(subresourceCount);
	for (std::size_t index = 0; index < subresourceCount; ++index)
	{
		const auto mip = mips.Read<CookedTextureMipHeader>();
		if (mip.reserved != 0 || mip.dataSize != mip.slicePitch)
		{
			throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid subresource header.", path.string()));
		}
		upload.Subresources.push_back({mip.width, mip.height, mip.rowPitch, mip.slicePitch});
	}
	upload.Bytes = std::move(bytes);
	if (!upload.IsValid())
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid upload layout or payload length.", path.string()));
	}
	return upload;
}
