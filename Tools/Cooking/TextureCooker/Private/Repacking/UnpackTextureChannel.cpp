// Keep the source dimensions, mip levels and array slices when separating a packed material map.

#include "TextureCookStages.h"

#include "Core/Public/Diagnostics/Error.h"

using namespace DirectX;

ScratchImage UnpackTextureChannel(const ScratchImage& pixels, TextureChannelMask mask)
{
	const unsigned channel = static_cast<unsigned>(mask) - static_cast<unsigned>(TextureChannelMask::Red);
	const bool bInvalidChannel = channel >= 4 || pixels.GetMetadata().format != DXGI_FORMAT_R32G32B32A32_FLOAT;
	if (bInvalidChannel)
	{
		throw Diagnostics::Error("Expected one channel of a linear RGBA texture.");
	}

	TexMetadata metadata = pixels.GetMetadata();
	metadata.format = DXGI_FORMAT_R32_FLOAT;
	ScratchImage plane;
	const auto result = plane.Initialize(metadata);
	CheckTextureOperation(result, "allocate channel");

	for (std::size_t index = 0; index < pixels.GetImageCount(); ++index)
	{
		const Image& input = pixels.GetImages()[index];
		const Image& output = plane.GetImages()[index];
		for (std::size_t row = 0; row < input.height; ++row)
		{
			const auto* rgba = reinterpret_cast<const float*>(input.pixels + row * input.rowPitch);
			auto* values = reinterpret_cast<float*>(output.pixels + row * output.rowPitch);
			for (std::size_t x = 0; x < input.width; ++x)
			{
				values[x] = rgba[4 * x + channel];
			}
		}
	}

	return plane;
}
