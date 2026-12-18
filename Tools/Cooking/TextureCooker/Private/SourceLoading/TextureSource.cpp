#include "PCH.h"

#include "SourceLoading/TextureSource.h"
#include "Processing/TextureProcessor.h"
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
		std::vector<std::uint8_t> bytes;
		std::string error;
		if (!Files::TryReadAllBytes(path, bytes, error, MaximumTextureSourceBytes))
		{
			throw Diagnostics::Error(error);
		}
		return bytes;
	}

	constexpr auto WicFlags = static_cast<WIC_FLAGS>(WIC_FLAGS_FORCE_RGB | WIC_FLAGS_NO_16BPP | WIC_FLAGS_IGNORE_SRGB);

	enum class NativeTextureFormat
	{
		Dds,
		Jpeg,
	};

	TextureSource LoadNativeTextureSource(std::span<const std::uint8_t> bytes, NativeTextureFormat format, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory)
	{
		const bool bDds = format == NativeTextureFormat::Dds;
		if (!bDds)
		{
			constexpr std::array<std::uint8_t, 3> jpegPrefix{0xff, 0xd8, 0xff};
			if (bytes.size() < jpegPrefix.size() || !std::ranges::equal(jpegPrefix, bytes.first(jpegPrefix.size())))
			{
				throw Diagnostics::Error("Source texture does not have a JPEG signature.");
			}
			thread_local const ComApartment comApartment;
		}

		TexMetadata admitted{};
		const HRESULT metadataResult = bDds ? GetMetadataFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, admitted) : GetMetadataFromWICMemory(bytes.data(), bytes.size(), WicFlags, admitted);
		CheckTextureOperation(metadataResult, "read source metadata");

		TextureSource source;
		const auto requiredMemory = MeasureTextureProcessingMemory(admitted, bytes.size(), policy);
		source.ProcessingMemory = processingMemory.Acquire(requiredMemory);

		const HRESULT decodeResult = bDds ? LoadFromDDSMemory(bytes.data(), bytes.size(), DDS_FLAGS_NONE, nullptr, source.Images)
		                                  : LoadFromWICMemory(bytes.data(), bytes.size(), WicFlags, nullptr, source.Images);

		CheckTextureOperation(decodeResult, "decode source");
		const auto& loaded = source.Images.GetMetadata();
		if (admitted.width != loaded.width || admitted.height != loaded.height || admitted.arraySize != loaded.arraySize || admitted.mipLevels != loaded.mipLevels || admitted.format != loaded.format)
		{
			throw Diagnostics::Error("Native source decode disagreed with admitted metadata.");
		}
		return source;
	}
}

using namespace TextureSourceLoading;

TextureSource LoadTextureSource(const std::filesystem::path& requestedPath, const std::filesystem::path& resolvedPath, const TextureCookPolicy& policy, TextureCookMemoryLimiter& processingMemory)
{
	const auto bytes = ReadSource(resolvedPath);
	const auto extension = Paths::GetLowercaseExtension(requestedPath);

	if (extension == L".exr")
	{
		return LoadExrTextureSource(bytes, policy, processingMemory);
	}
	if (extension == L".png" || extension == L".tga")
	{
		return LoadRasterTextureSource(bytes, policy, processingMemory);
	}
	if (extension == L".dds")
	{
		return LoadNativeTextureSource(bytes, NativeTextureFormat::Dds, policy, processingMemory);
	}
	if (extension == L".jpg" || extension == L".jpeg")
	{
		return LoadNativeTextureSource(bytes, NativeTextureFormat::Jpeg, policy, processingMemory);
	}
	throw Diagnostics::Error("Unsupported source texture extension.");
}
