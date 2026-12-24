#include "SourceLoading/TextureSource.h"
#include "Core/Public/Diagnostics/Error.h"

#include <tinyexr.h>

#include <memory>
#include <string>

DirectX::ScratchImage LoadExrTextureSource(std::span<const std::uint8_t> bytes)
{
	int width = 0;
	int height = 0;
	float* decoded = nullptr;
	const char* message = nullptr;
	const int result = LoadEXRFromMemory(&decoded, &width, &height, bytes.data(), bytes.size(), &message);
	const std::unique_ptr<const char, decltype(&FreeEXRErrorMessage)> error(message, &FreeEXRErrorMessage);
	const std::unique_ptr<float, decltype(&std::free)> pixels(decoded, &std::free);
	if (result != TINYEXR_SUCCESS)
	{
		throw Diagnostics::Error(std::string("Unable to decode EXR source: ") + (error ? error.get() : "unsupported layout"));
	}
	return CopyDecodedImage(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, pixels.get());
}
