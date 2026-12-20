#include "PCH.h"
#include "Cooking/CookedTextureAssetWriter.h"
#include "Textures/CookedTextureAsset.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <DirectXTex.h>

#include <utility>

void StageCookedTextureAsset(const DirectX::ScratchImage& texture, TextureMipPolicy policy, const std::filesystem::path& stagedOutputPath)
{
	const auto& metadata = texture.GetMetadata();
	const auto levels = policy == TextureMipPolicy::NoMips ? 1u : metadata.mipLevels;
	const auto subresourceCount = metadata.arraySize * levels;
	const auto intent = DirectX::IsSRGB(metadata.format) ? TextureFormatIntent::ColorSrgb : TextureFormatIntent::DataLinear;
	const auto dimension = metadata.IsCubemap() ? TextureResourceDimension::TextureCube : TextureResourceDimension::Texture2D;
	const CookedTextureAssetHeader header{
		.width = static_cast<std::uint32_t>(metadata.width),
		.height = static_cast<std::uint32_t>(metadata.height),
		.format = static_cast<std::uint32_t>(metadata.format),
		.formatIntent = static_cast<std::uint32_t>(intent),
		.mipCount = static_cast<std::uint32_t>(levels),
		.packedLayout = PackCookedTextureLayout(dimension, static_cast<std::uint16_t>(metadata.arraySize))};

	// The cooked layout places all mip records before the corresponding pixel payloads.
	Files::BinaryFileWriter output(stagedOutputPath);
	output.WriteValue(header);
	for (std::size_t index = 0; index < subresourceCount; ++index)
	{
		const auto* image = texture.GetImage(index % levels, index / levels, 0);
		if (!image || !image->pixels || !std::in_range<std::uint32_t>(image->slicePitch))
		{
			throw Diagnostics::Error("Native output contains an invalid or oversized subresource.");
		}
		const auto bytes = static_cast<std::uint32_t>(image->slicePitch);
		const CookedTextureMipHeader mip{
			.width = static_cast<std::uint32_t>(image->width),
			.height = static_cast<std::uint32_t>(image->height),
			.rowPitch = static_cast<std::uint32_t>(image->rowPitch),
			.slicePitch = bytes,
			.dataSize = bytes};
		output.WriteValue(mip);
	}
	for (std::size_t index = 0; index < subresourceCount; ++index)
	{
		const auto& image = *texture.GetImage(index % levels, index / levels, 0);
		output.WriteBytes(image.pixels, image.slicePitch);
	}
	output.Close();
}
