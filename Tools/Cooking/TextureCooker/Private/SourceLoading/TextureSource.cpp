#include "SourceLoading/TextureSource.h"
#include "Processing/TextureProcessor.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Paths/PathUtils.h"

using namespace DirectX;

static constexpr std::size_t MaximumSourceBytes = 128ull * 1024ull * 1024ull;

ScratchImage CopyDecodedImage(DXGI_FORMAT format, int width, int height, const void* pixels)
{
	ScratchImage image;
	CheckTextureOperation(image.Initialize2D(format, width, height, 1, 1), "allocate decoded image");
	std::memcpy(image.GetPixels(), pixels, image.GetPixelsSize());
	return image;
}

static ScratchImage DecodeTextureSource(const std::filesystem::path& path)
{
	const Files::MappedFile source(path, MaximumSourceBytes);
	const auto bytes = source.GetBytes();
	const auto extension = Paths::GetLowercaseExtension(path);
	if (extension == L".exr")
	{
		return LoadExrTextureSource(bytes);
	}

	ScratchImage image;
	if (extension == L".dds")
	{
		CheckTextureOperation(LoadFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, nullptr, image), "decode DDS source");
		return image;
	}
	if (extension == L".hdr" || extension == L".hdri")
	{
		CheckTextureOperation(LoadFromHDRMemory(bytes.data(), bytes.size(), nullptr, image), "decode HDR source");
		return image;
	}
	const bool bJpeg = extension == L".jpg" || extension == L".jpeg";
	if (bJpeg || extension == L".png" || extension == L".tga")
	{
		return LoadRasterTextureSource(bytes);
	}
	throw Diagnostics::Error("Unsupported source texture extension.");
}

ScratchImage LoadTextureSource(const std::filesystem::path& path, const TextureCookPolicy& policy)
{
	auto image = DecodeTextureSource(path);
	ValidateTextureSource(image.GetMetadata(), policy);
	return image;
}
