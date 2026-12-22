#include "SourceLoading/TextureSource.h"
#include "Processing/TextureProcessor.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/MappedFile.h"
#include "Core/Public/Paths/PathUtils.h"

#include <string>

using namespace DirectX;

void TextureSource::CopyFlatImage(const TexMetadata& metadata, int width, int height, const void* pixels, std::string_view kind)
{
	if (!pixels || metadata.width != width || metadata.height != height)
	{
		throw Diagnostics::Error(std::string(kind) + " source decode failed or disagreed with admitted metadata.");
	}
	CheckTextureOperation(Images.Initialize(metadata), "allocate imported " + std::string(kind));
	std::memcpy(Images.GetPixels(), pixels, Images.GetPixelsSize());
}

static TextureSource LoadNativeTextureSource(std::span<const std::uint8_t> bytes, bool bRadianceHdr, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory)
{
	TexMetadata admitted{};
	const auto metadataResult = bRadianceHdr ? GetMetadataFromHDRMemory(bytes.data(), bytes.size(), admitted)
	                                         : GetMetadataFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, admitted);
	CheckTextureOperation(metadataResult, "read native texture metadata");
	TextureSource source(admitted, bytes.size(), policy, processingMemory);

	const auto decodeResult = bRadianceHdr ? LoadFromHDRMemory(bytes.data(), bytes.size(), nullptr, source.Images)
	                                      : LoadFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, nullptr, source.Images);
	CheckTextureOperation(decodeResult, "decode native texture source");
	const auto& loaded = source.Images.GetMetadata();
	if (admitted.width != loaded.width || admitted.height != loaded.height || admitted.arraySize != loaded.arraySize || admitted.mipLevels != loaded.mipLevels || admitted.format != loaded.format)
	{
		throw Diagnostics::Error("Native texture decode disagreed with admitted metadata.");
	}
	return source;
}

TextureSource LoadTextureSource(const std::filesystem::path& requestedPath, const std::filesystem::path& resolvedPath, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory)
{
	const Files::MappedFile source(resolvedPath, MaximumTextureSourceBytes);
	const auto bytes = source.GetBytes();
	const auto extension = Paths::GetLowercaseExtension(requestedPath);

	if (extension == L".exr")
	{
		return LoadExrTextureSource(bytes, policy, processingMemory);
	}
	const bool bRadianceHdr = extension == L".hdr" || extension == L".hdri";
	if (bRadianceHdr || extension == L".dds")
	{
		return LoadNativeTextureSource(bytes, bRadianceHdr, policy, processingMemory);
	}
	const bool bJpeg = extension == L".jpg" || extension == L".jpeg";
	if (bJpeg || extension == L".png" || extension == L".tga")
	{
		const bool bJpegSignature = bytes.size() >= 3 && bytes[0] == 0xff && bytes[1] == 0xd8 && bytes[2] == 0xff;
		if (bJpeg != bJpegSignature)
		{
			throw Diagnostics::Error("Source texture JPEG signature and extension disagree.");
		}
		return LoadRasterTextureSource(bytes, policy, processingMemory);
	}
	throw Diagnostics::Error("Unsupported source texture extension.");
}
