#include "Levels/CookedContentReadiness.h"
#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/AssetLoadBudget.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "ToolSupport/Public/ProjectLevelCatalog.h"
#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"
#include "RHI/Public/Textures/CookedTextureAsset.h"

#include <algorithm>

namespace SparkleLauncher
{
	static bool CookedTexturesArePresent(const std::filesystem::path& cooked)
	{
		const auto textures = cooked / "Textures";
		const Files::DirectoryReadLock publication(textures / "Defaults");
		return std::ranges::all_of(
			DefaultTexturePaths,
			[&textures, &publication](const char* texture)
			{
				const auto file = publication.Map(textures / texture);
				Files::BinarySpanReader reader(file.GetBytes());
				const auto header = reader.Read<CookedTextureAssetHeader>();
				if (!header.HasExpectedMagic() || header.mipCount == 0)
				{
					return false;
				}
				const auto firstMip = reader.Read<CookedTextureMipHeader>();
				return firstMip.dataSize != 0 && firstMip.dataSize <= reader.GetRemainingByteCount();
			});
	}

	static bool CookedShadersArePresent(const std::filesystem::path& shaders, ShaderTarget target)
	{
		const Files::DirectoryReadLock publication(shaders);
		const auto map = publication.Map(Filesystem::GetGlobalShaderMapPath(shaders));
		const auto library = publication.Map(Filesystem::GetCookedShaderLibraryPath(shaders));
		Files::BinarySpanReader entries(map.GetBytes());
		Files::BinarySpanReader code(library.GetBytes());
		const auto mapHeader = entries.Read<GlobalShaderMapHeader>();
		const auto libraryHeader = code.Read<CookedShaderLibraryHeader>();
		const bool bExpectedHeaders = mapHeader.HasExpectedLayout() && libraryHeader.Magic == kCookedShaderLibraryMagic;
		const bool bSamePublication = mapHeader.PublicationHash != 0 && mapHeader.PublicationHash == libraryHeader.PublicationHash;
		const bool bHasCode = libraryHeader.RecordCount != 0 && libraryHeader.CodeBlobSizeInBytes != 0;
		const bool bComplete = map.GetBytes().size() == MeasureGlobalShaderMap(mapHeader) && library.GetBytes().size() == MeasureCookedShaderLibrary(libraryHeader);
		if (!bExpectedHeaders || !bSamePublication || !bHasCode || !bComplete)
		{
			return false;
		}
		for (std::uint32_t index = 0; index < mapHeader.EntryCount; ++index)
		{
			const auto entry = entries.Read<GlobalShaderMapEntry>();
			if (entry.Target == target && entry.BinaryFormat == GetShaderBinaryFormat(target))
			{
				return true;
			}
		}
		return false;
	}

	static bool HasPreparedMesh(const Files::DirectoryReadLock& publication, const std::filesystem::path& cooked, const SceneMeshReference& reference)
	{
		const auto meshPath = Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId, cooked);
		const auto mesh = publication.Map(meshPath);
		return Assets::IsCompleteMesh(mesh.GetBytes(), reference.meshAssetKind);
	}

	bool HasPreparedLevelScene(const std::filesystem::path& cooked, const ProjectLevelCatalogEntry& level)
	{
		try
		{
			const auto sceneAsset = LevelParsing::ReadLevelDescription(level.sourcePath).sceneAsset;
			if (sceneAsset.empty())
			{
				return true;
			}
			const Files::DirectoryReadLock publication(cooked);
			const auto manifestPath = Paths::CookedSceneAsset(sceneAsset, cooked);
			const auto manifest = publication.Map(manifestPath);
			Assets::AssetLoadBudget budget;
			const SceneDesc scene = Assets::ReadScene(manifest.GetBytes(), budget);
			return std::ranges::all_of(
				scene.meshAssetReferences,
				[&publication, &cooked](const SceneMeshReference& reference)
				{
					return HasPreparedMesh(publication, cooked, reference);
				});
		}
		catch (const Diagnostics::Error&)
		{
			return false;
		}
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
