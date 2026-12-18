#include "Levels/CookedContentReadiness.h"
#include "Core/Public/Assets/DefaultTexture.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "RHI/Public/Shaders/ShaderMap.h"
#include "RHI/Public/Textures/CookedTextureAsset.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <system_error>

namespace SparkleLauncher
{
	bool CookedContentReadiness::IsReady() const noexcept
	{
		return bTexturesReady && Shaders == CookedShaderPublicationState::Ready;
	}

	static bool CookedTexturesArePresent(const std::filesystem::path& cooked)
	{
		const auto textures = cooked / "Textures";
		std::error_code error;
		for (const auto* marker : {".publication-incomplete", "Defaults/.publication-incomplete"})
		{
			if (std::filesystem::exists(textures / marker, error) || error)
			{
				return false;
			}
		}
		return std::ranges::all_of(
		    DefaultTextureDescs,
		    [&textures](const DefaultTextureDesc& texture)
		    {
			    std::ifstream stream(textures / texture.path, std::ios::binary);
			    CookedTextureAssetHeader header;
			    CookedTextureMipHeader firstMip;
			    return stream.read(reinterpret_cast<char*>(&header), sizeof(header)) && header.HasExpectedMagic() && header.mipCount != 0
			        && stream.read(reinterpret_cast<char*>(&firstMip), sizeof(firstMip)) && firstMip.dataSize != 0
			        && stream.seekg(firstMip.dataSize - 1, std::ios::cur).get() != std::char_traits<char>::eof();
		    });
	}

	static bool MatchesShaderPublication(const std::filesystem::path& mapPath, const std::filesystem::path& libraryPath, ShaderTarget target)
	{
		std::ifstream map(mapPath, std::ios::binary | std::ios::ate);
		std::ifstream library(libraryPath, std::ios::binary | std::ios::ate);
		const auto mapBytes = map.tellg();
		const auto libraryBytes = library.tellg();
		GlobalShaderMapHeader mapHeader;
		CookedShaderLibraryHeader libraryHeader;
		const bool bReadMap = static_cast<bool>(map.seekg(0).read(reinterpret_cast<char*>(&mapHeader), sizeof(mapHeader)));
		const bool bReadLibrary = bReadMap && static_cast<bool>(library.seekg(0).read(reinterpret_cast<char*>(&libraryHeader), sizeof(libraryHeader)));
		if (!bReadLibrary)
		{
			return false;
		}
		const auto mapEntriesEnd = sizeof(mapHeader) + sizeof(GlobalShaderMapEntry) * static_cast<std::uintmax_t>(mapHeader.EntryCount);
		const auto libraryEnd = sizeof(libraryHeader) + sizeof(CookedShaderCodeRecord) * static_cast<std::uintmax_t>(libraryHeader.RecordCount) + libraryHeader.CodeBlobSizeInBytes;
		const bool bExpectedMagic = mapHeader.Magic == kGlobalShaderMapMagic && libraryHeader.Magic == kCookedShaderLibraryMagic;
		const bool bSamePublication = mapHeader.PublicationHash != 0 && mapHeader.PublicationHash == libraryHeader.PublicationHash;
		const bool bHasCode = libraryHeader.RecordCount != 0 && libraryHeader.CodeBlobSizeInBytes != 0;
		const bool bMapComplete = static_cast<std::uintmax_t>(static_cast<std::streamoff>(mapBytes)) >= mapEntriesEnd;
		const bool bLibraryComplete = static_cast<std::uintmax_t>(static_cast<std::streamoff>(libraryBytes)) == libraryEnd;
		if (!bExpectedMagic || !bSamePublication || !bHasCode || !bMapComplete || !bLibraryComplete)
		{
			return false;
		}
		for (std::uint32_t index = 0; index < mapHeader.EntryCount; ++index)
		{
			GlobalShaderMapEntry entry;
			if (!map.read(reinterpret_cast<char*>(&entry), sizeof(entry)))
			{
				return false;
			}
			if (entry.Target == target && entry.BinaryFormat == GetShaderBinaryFormat(target))
			{
				return true;
			}
		}
		return false;
	}

	static CookedShaderPublicationState InspectCookedShaderPublication(const std::filesystem::path& cookedShaderDirectory, ShaderTarget target)
	{
		std::error_code errorCode;
		if (std::filesystem::exists(cookedShaderDirectory / ".publication-incomplete", errorCode) || errorCode)
		{
			return CookedShaderPublicationState::Invalid;
		}

		const std::array requiredArtifacts = {Filesystem::BuildGlobalShaderMapPath(cookedShaderDirectory), Filesystem::BuildCookedShaderLibraryPath(cookedShaderDirectory)};

		for (const auto& artifact : requiredArtifacts)
		{
			if (!std::filesystem::is_regular_file(artifact, errorCode) || std::filesystem::file_size(artifact, errorCode) == 0 || errorCode)
			{
				return CookedShaderPublicationState::Missing;
			}
		}
		return MatchesShaderPublication(requiredArtifacts[0], requiredArtifacts[1], target) ? CookedShaderPublicationState::Ready : CookedShaderPublicationState::Invalid;
	}

	CookedContentReadiness InspectCookedContentReadiness(const std::filesystem::path& cooked, std::string_view graphicsApi)
	{
		const auto target = GetRuntimeShaderTarget(graphicsApi == "vulkan" ? ShaderBinaryFormat::SpirV : ShaderBinaryFormat::Dxil);
		return CookedContentReadiness{.bTexturesReady = CookedTexturesArePresent(cooked), .Shaders = InspectCookedShaderPublication(cooked / "Shaders", target)};
	}
}
