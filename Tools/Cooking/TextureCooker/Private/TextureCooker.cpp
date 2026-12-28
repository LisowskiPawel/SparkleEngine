// Cooks a source texture into the texture file the runtime loads.

#include "TextureCookStages.h"

#include "Assets/Public/Textures/CookedTextureAsset.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

#include <span>
#include <utility>

static CookedTextureAssetHeader DescribeCookedTexture(const DirectX::TexMetadata& metadata)
{
	const auto intent = DirectX::IsSRGB(metadata.format) ? TextureFormatIntent::ColorSrgb : TextureFormatIntent::DataLinear;
	const auto dimension = metadata.IsCubemap() ? RhiTextureDimension::TextureCube : RhiTextureDimension::Texture2D;
	return {
		.width = static_cast<std::uint32_t>(metadata.width),
		.height = static_cast<std::uint32_t>(metadata.height),
		.format = static_cast<std::uint32_t>(metadata.format),
		.formatIntent = static_cast<std::uint32_t>(intent),
		.mipCount = static_cast<std::uint32_t>(metadata.mipLevels),
		.packedLayout = PackCookedTextureLayout(dimension, static_cast<std::uint16_t>(metadata.arraySize))};
}

void CookTexture(const TextureCookRequest& request, const std::filesystem::path& cookedPath)
{
	DirectX::ScratchImage source = LoadTextureSource(request);
	const DirectX::ScratchImage texture = ProcessTexture(request.policy, std::move(source));
	const std::span images(texture.GetImages(), texture.GetImageCount());

	// All mip records come before the pixels.
	Files::BinaryFileWriter output(cookedPath);
	const CookedTextureAssetHeader header = DescribeCookedTexture(texture.GetMetadata());
	output.WriteValue(header);
	for (const DirectX::Image& image : images)
	{
		if (!std::in_range<std::uint32_t>(image.slicePitch))
		{
			throw Diagnostics::Error("A mip level exceeds the 4 GiB limit of the cooked texture file.");
		}
		const CookedTextureMipHeader mip{
			.width = static_cast<std::uint32_t>(image.width),
			.height = static_cast<std::uint32_t>(image.height),
			.rowPitch = static_cast<std::uint32_t>(image.rowPitch),
			.slicePitch = static_cast<std::uint32_t>(image.slicePitch),
			.dataSize = static_cast<std::uint32_t>(image.slicePitch)};
		output.WriteValue(mip);
	}
	for (const DirectX::Image& image : images)
	{
		output.WriteBytes(image.pixels, image.slicePitch);
	}
	output.Close();
}
