#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "Textures/CookedTextureLoader.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/FileUtils.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "RHI/Public/Textures/CookedTextureAsset.h"

#include <format>
#include <algorithm>
#include <bit>
#include <limits>
#include <string>
#include <span>
#include <system_error>

static PixelFormat AdmitHeader(const CookedTextureAssetHeader& header, const std::filesystem::path& path)
{
	const bool bExtentInRange = header.width != 0 && header.height != 0 && header.width <= kMaximumCookedTextureDimension && header.height <= kMaximumCookedTextureDimension;
	const auto layers = header.GetArraySize();
	const auto dimension = header.GetDimension();
	const bool bLayerLayout = layers != 0 && layers <= kMaximumCookedTextureArraySize && header.packedLayout == PackCookedTextureLayout(dimension, layers);
	const bool bValidMipCount = header.mipCount != 0 && header.mipCount <= std::bit_width(std::max(header.width, header.height));
	if (!header.HasExpectedMagic() || !bExtentInRange || !bLayerLayout || !bValidMipCount)
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid header.", path.string()));
	}
	const auto format = PixelFormatFromSerializedTextureFormat(header.format);
	const auto intent = IsSrgbPixelFormat(format) ? TextureFormatIntent::ColorSrgb : TextureFormatIntent::DataLinear;
	if (header.formatIntent != static_cast<std::uint32_t>(intent))
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' has a format intent that contradicts its pixel format.", path.string()));
	}
	return format;
}

static std::size_t CalculateMaximumCookedTextureFileBytes(std::uint64_t maximumDecodedBytes) noexcept
{
	constexpr auto maximumHeaders = sizeof(CookedTextureAssetHeader) + sizeof(CookedTextureMipHeader) * kMaximumCookedTextureMipCount * kMaximumCookedTextureArraySize;
	constexpr auto maximumPayload = (std::numeric_limits<std::size_t>::max)() - maximumHeaders;
	return static_cast<std::size_t>(std::min<std::uint64_t>(maximumDecodedBytes, maximumPayload)) + maximumHeaders;
}

std::uint64_t GetCookedTextureDecodeReservation(const std::filesystem::path& texturePath, std::uint64_t maximumDecodedBytes)
{
	std::error_code error;
	const auto fileBytes = std::filesystem::file_size(texturePath, error);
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

CookedTextureFilePayload ReadCookedTexturePayload(const std::filesystem::path& texturePath, std::uint64_t maximumDecodedBytes)
{
	CookedTextureFilePayload payload;
	const auto resolvedPath = Filesystem::ResolveCookedTexturePath(texturePath);
	if (!resolvedPath)
	{
		throw Diagnostics::Error("Cooked texture not found or not a .stex product: '" + texturePath.string() + "'.");
	}
	payload.ResolvedPath = *resolvedPath;
	const Files::FileSetReadScope publication(payload.ResolvedPath.parent_path());
	const auto maximumFileBytes = CalculateMaximumCookedTextureFileBytes(maximumDecodedBytes);
	std::string errorMessage;
	if (!Files::TryReadAllBytes(payload.ResolvedPath, payload.Bytes, errorMessage, maximumFileBytes))
	{
		throw Diagnostics::Error(std::format("Could not read cooked texture '{}': {}", payload.ResolvedPath.string(), errorMessage));
	}
	return payload;
}

RhiTextureUploadDesc DecodeCookedTexture(const CookedTextureFilePayload& payload, std::uint64_t maximumDecodedBytes)
{
	if (payload.ResolvedPath.empty() || payload.Bytes.empty())
	{
		throw Diagnostics::Error("Cooked texture decode received an empty file payload.");
	}

	Files::BinarySpanReader reader(payload.Bytes);
	const auto header = reader.Read<CookedTextureAssetHeader>();
	const auto format = AdmitHeader(header, payload.ResolvedPath);
	const std::size_t subresourceCount = static_cast<std::size_t>(header.mipCount) * header.GetArraySize();
	const auto mipHeaders = reader.ReadArray<CookedTextureMipHeader>(subresourceCount);

	std::uint64_t decodedBytes = 0;
	for (const auto& mip : mipHeaders)
	{
		if (mip.reserved != 0 || mip.dataSize != mip.slicePitch)
		{
			throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid subresource header.", payload.ResolvedPath.string()));
		}
		if (mip.dataSize > maximumDecodedBytes - decodedBytes)
		{
			throw Diagnostics::Error(std::format("Cooked texture asset '{}' exceeds its decoded-byte reservation.", payload.ResolvedPath.string()));
		}
		decodedBytes += mip.dataSize;
	}
	if (decodedBytes != reader.GetRemainingByteCount())
	{
		throw Diagnostics::Error(std::format("Cooked texture asset '{}' payload length does not match its subresources.", payload.ResolvedPath.string()));
	}

	RhiTextureUploadDesc textureUpload;
	textureUpload.Width = header.width;
	textureUpload.Height = header.height;
	textureUpload.ArraySize = header.GetArraySize();
	textureUpload.Dimension = header.GetDimension();
	textureUpload.Format = format;
	textureUpload.ArraySlices.resize(textureUpload.ArraySize);
	for (auto& slice : textureUpload.ArraySlices)
	{
		slice.reserve(header.mipCount);
	}

	const std::uint32_t mipCount = header.mipCount;
	for (std::uint32_t subresourceIndex = 0; subresourceIndex < static_cast<std::uint32_t>(mipHeaders.size()); ++subresourceIndex)
	{
		const CookedTextureMipHeader& mipHeader = mipHeaders[subresourceIndex];
		RhiTextureMipUploadData mipLevel;
		mipLevel.Width = mipHeader.width;
		mipLevel.Height = mipHeader.height;
		mipLevel.RowPitch = mipHeader.rowPitch;
		mipLevel.SlicePitch = mipHeader.slicePitch;

		const auto mipPayload = reader.ReadBytes(mipHeader.dataSize);
		mipLevel.Data.assign(mipPayload.begin(), mipPayload.end());

		const std::uint32_t arraySliceIndex = subresourceIndex / mipCount;
		textureUpload.ArraySlices[arraySliceIndex].push_back(std::move(mipLevel));
	}

	if (!textureUpload.IsValid())
	{
		throw Diagnostics::Error(std::format("Cooked texture '{}' has an invalid upload layout.", payload.ResolvedPath.string()));
	}
	return textureUpload;
}
