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
	CookedTextureAssetHeader describeCookedTexture = {
		.Width = static_cast<std::uint32_t>(metadata.width),
		.Height = static_cast<std::uint32_t>(metadata.height),
		.Format = static_cast<std::uint32_t>(metadata.format),
		.FormatIntent = static_cast<std::uint32_t>(intent),
		.MipCount = static_cast<std::uint32_t>(metadata.mipLevels),
		.PackedLayout = PackCookedTextureLayout(dimension, static_cast<std::uint16_t>(metadata.arraySize))};
	return describeCookedTexture;
}

void CookTexture(const TextureCookRequest& request, const std::filesystem::path& cookedPath)
{
	DirectX::ScratchImage source = LoadTextureSource(request);
	const DirectX::ScratchImage texture = ProcessTexture(request.Policy, std::move(source));
	const std::span images(texture.GetImages(), texture.GetImageCount());

	// All mip records come before the pixels.
	Files::BinaryFileWriter output(cookedPath);
	const auto& metadata = texture.GetMetadata();
	const CookedTextureAssetHeader header = DescribeCookedTexture(metadata);
	output.WriteValue(header);

	for (const DirectX::Image& image : images)
	{
		const bool bUint32T = std::in_range<std::uint32_t>(image.slicePitch);
		if (!bUint32T)
		{
			throw Diagnostics::Error("A mip level exceeds the 4 GiB limit of the cooked texture file.");
		}

		const CookedTextureMipHeader mip{
			.Width = static_cast<std::uint32_t>(image.width),
			.Height = static_cast<std::uint32_t>(image.height),
			.RowPitch = static_cast<std::uint32_t>(image.rowPitch),
			.SlicePitch = static_cast<std::uint32_t>(image.slicePitch),
			.DataSize = static_cast<std::uint32_t>(image.slicePitch)};
		output.WriteValue(mip);
	}

	for (const DirectX::Image& image : images)
	{
		output.WriteBytes(image.pixels, image.slicePitch);
	}

	output.Close();
}
