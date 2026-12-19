#include "Levels/CookedContentReadiness.h"
#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Shaders/ShaderMap.h"
#include "RHI/Public/Textures/CookedTextureAsset.h"

#include <algorithm>
#include <fstream>

namespace SparkleLauncher
{
	static bool CookedTexturesArePresent(const std::filesystem::path& cooked)
	{
		const auto textures = cooked / "Textures";
		const Files::FileSetReadScope publication(textures / "Defaults");
		return std::ranges::all_of(
		    DefaultTextureDescs,
		    [&textures](const DefaultTextureDesc& texture)
		    {
			    std::ifstream stream(textures / texture.path, std::ios::binary);
			    CookedTextureAssetHeader header;
			    CookedTextureMipHeader firstMip;
			    const bool bReadHeader = static_cast<bool>(stream.read(reinterpret_cast<char*>(&header), sizeof(header)));
			    const bool bHasMips = header.HasExpectedMagic() && header.mipCount != 0;
			    if (!bReadHeader || !bHasMips)
			    {
				    return false;
			    }
			    const bool bReadMip = static_cast<bool>(stream.read(reinterpret_cast<char*>(&firstMip), sizeof(firstMip)));
			    const bool bHasData = bReadMip && firstMip.dataSize != 0;
			    return bHasData && stream.seekg(firstMip.dataSize - 1, std::ios::cur).get() != std::char_traits<char>::eof();
		    });
	}

	static bool CookedShadersArePresent(const std::filesystem::path& shaders, ShaderTarget target)
	{
		const Files::FileSetReadScope publication(shaders);
		std::ifstream map(Filesystem::BuildGlobalShaderMapPath(shaders), std::ios::binary | std::ios::ate);
		std::ifstream library(Filesystem::BuildCookedShaderLibraryPath(shaders), std::ios::binary | std::ios::ate);
		const std::streamoff mapBytes = map.tellg();
		const std::streamoff libraryBytes = library.tellg();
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
		const bool bMapComplete = static_cast<std::uintmax_t>(mapBytes) >= mapEntriesEnd;
		const bool bLibraryComplete = static_cast<std::uintmax_t>(libraryBytes) == libraryEnd;
		const bool bMatchingHeaders = bExpectedMagic && bSamePublication;
		const bool bCompleteFiles = bMapComplete && bLibraryComplete;
		const bool bValidPublication = bMatchingHeaders && bCompleteFiles;
		if (!bValidPublication || !bHasCode)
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

	bool HasPreparedSharedContent(const std::filesystem::path& cooked, std::string_view graphicsApi)
	{
		const auto target = GetRuntimeShaderTarget(graphicsApi == "vulkan" ? ShaderBinaryFormat::SpirV : ShaderBinaryFormat::Dxil);
		try
		{
			return CookedTexturesArePresent(cooked) && CookedShadersArePresent(cooked / "Shaders", target);
		}
		catch (const Diagnostics::Error&)
		{
			return false;
		}
	}
}
