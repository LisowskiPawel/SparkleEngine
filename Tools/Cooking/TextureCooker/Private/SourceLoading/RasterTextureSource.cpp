#include "SourceLoading/TextureSource.h"
#include "Core/Public/Diagnostics/Error.h"

#include <stb_image.h>

#include <memory>
#include <string>

DirectX::ScratchImage LoadRasterTextureSource(std::span<const std::uint8_t> bytes)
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
