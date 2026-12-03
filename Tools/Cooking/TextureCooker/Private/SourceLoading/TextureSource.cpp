#include "PCH.h"

#include "SourceLoading/TextureSource.h"
#include "Processing/TextureProcessor.h"
#include "TextureCookRequestList.h"
#include "SourceAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <algorithm>
#include <array>
#include <vector>
#include <Windows.h>
#include <objbase.h>

using namespace DirectX;

namespace TextureSourceLoading
{
	class ComApartment final
	{
	public:
		ComApartment();
		~ComApartment();
		ComApartment(const ComApartment&) = delete;
		ComApartment& operator=(const ComApartment&) = delete;

	private:
		HRESULT m_result;
	};

	ComApartment::ComApartment() :
	    m_result(CoInitializeEx(nullptr, COINIT_MULTITHREADED))
	{
		if (FAILED(m_result) && m_result != RPC_E_CHANGED_MODE)
		{
			throw Diagnostics::Error("Failed to initialize COM for source texture loading.");
		}
	}

	ComApartment::~ComApartment()
	{
		if (SUCCEEDED(m_result))
		{
			CoUninitialize();
		}
	}

	std::vector<std::uint8_t> ReadSource(const std::filesystem::path& path)
	{
		const auto resolved = SparkleTools::ResolveSourceAssetPath(path, SparkleTools::SourceAssetType::Texture);
		if (!resolved)
		{
			throw Diagnostics::Error("Unable to resolve source texture.");
		}
		std::vector<std::uint8_t> bytes;
		std::string error;
		if (!Files::TryReadAllBytes(*resolved, bytes, error, MaximumTextureSourceBytes))
		{
			throw Diagnostics::Error(error);
		}
		return bytes;
	}

	constexpr auto WicFlags = static_cast<WIC_FLAGS>(WIC_FLAGS_FORCE_RGB | WIC_FLAGS_NO_16BPP | WIC_FLAGS_IGNORE_SRGB);

	enum class NativeTextureFormat
	{
		Dds,
		RadianceHdr,
		Jpeg,
	};

	TexMetadata ReadNativeMetadata(std::span<const std::uint8_t> bytes, NativeTextureFormat format)
	{
		TexMetadata metadata{};
		HRESULT result = E_INVALIDARG;
		switch (format)
		{
			case NativeTextureFormat::Dds:
				result = GetMetadataFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, metadata);
				break;
			case NativeTextureFormat::RadianceHdr:
				result = GetMetadataFromHDRMemory(bytes.data(), bytes.size(), metadata);
				break;
			case NativeTextureFormat::Jpeg:
			{
				constexpr std::array<std::uint8_t, 3> jpegPrefix{0xff, 0xd8, 0xff};
				if (bytes.size() < jpegPrefix.size() || !std::ranges::equal(jpegPrefix, bytes.first(jpegPrefix.size())))
				{
					throw Diagnostics::Error("Source texture does not have a JPEG signature.");
				}
				thread_local const ComApartment comApartment;
				result = GetMetadataFromWICMemory(bytes.data(), bytes.size(), WicFlags, metadata);
				break;
			}
		}
		CheckTextureOperation(result, "read source metadata");
		return metadata;
	}

	ScratchImage DecodeNativeSource(std::span<const std::uint8_t> bytes, NativeTextureFormat format, const TexMetadata& admitted)
	{
		ScratchImage images;
		HRESULT result = E_INVALIDARG;
		switch (format)
		{
			case NativeTextureFormat::Dds:
				result = LoadFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, nullptr, images);
				break;
			case NativeTextureFormat::RadianceHdr:
				result = LoadFromHDRMemory(bytes.data(), bytes.size(), nullptr, images);
				break;
			case NativeTextureFormat::Jpeg:
				result = LoadFromWICMemory(bytes.data(), bytes.size(), WicFlags, nullptr, images);
				break;
		}
		CheckTextureOperation(result, "decode source");

		const auto& loaded = images.GetMetadata();
		if (admitted.width != loaded.width || admitted.height != loaded.height || admitted.arraySize != loaded.arraySize || admitted.mipLevels != loaded.mipLevels || admitted.format != loaded.format)
		{
			throw Diagnostics::Error("Native source decode disagreed with admitted metadata.");
		}
		return images;
	}

	TextureSource LoadNativeTextureSource(std::span<const std::uint8_t> bytes, NativeTextureFormat format, const TextureCookRequest& request, TextureCookMemoryLimiter& processingMemory)
	{
		const auto metadata = ReadNativeMetadata(bytes, format);
		TextureSource source;
		const auto requiredMemory = MeasureTextureProcessingMemory(metadata, bytes.size(), request);
		source.ProcessingMemory = processingMemory.Acquire(requiredMemory);
		source.Images = DecodeNativeSource(bytes, format, metadata);
		return source;
	}
}

using namespace TextureSourceLoading;

TextureSource LoadTextureSource(const TextureCookRequest& request, TextureCookMemoryLimiter& processingMemory)
{
	const auto bytes = ReadSource(request.sourcePath);
	const auto extension = Paths::GetLowercaseExtension(request.sourcePath);

	if (extension == L".exr")
	{
		return LoadExrTextureSource(bytes, request, processingMemory);
	}
	if (extension == L".png" || extension == L".tga")
	{
		return LoadRasterTextureSource(bytes, request, processingMemory);
	}
	if (extension == L".dds")
	{
		return LoadNativeTextureSource(bytes, NativeTextureFormat::Dds, request, processingMemory);
	}
	if (extension == L".hdr" || extension == L".hdri")
	{
		return LoadNativeTextureSource(bytes, NativeTextureFormat::RadianceHdr, request, processingMemory);
	}
	if (extension == L".jpg" || extension == L".jpeg")
	{
		return LoadNativeTextureSource(bytes, NativeTextureFormat::Jpeg, request, processingMemory);
	}
	throw Diagnostics::Error("Unsupported source texture extension.");
}
