// Answers whether the cooked content a level needs is present and usable, without loading it.

#include "Levels/CookedContentReadiness.h"
#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/AssetLoadBudget.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Scene/SceneDesc.h"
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
		const std::filesystem::path textures = cooked / "Textures";
		const Files::DirectoryReadLock lock(textures / "Defaults");
		return std::ranges::all_of(
			DefaultTexturePaths,
			[&textures, &lock](const char* texture)
			{
				const Files::MappedFile file = lock.Map(textures / texture);
				Files::BinarySpanReader reader(file.GetBytes());
				const CookedTextureAssetHeader header = reader.Read<CookedTextureAssetHeader>();
				if (!header.HasExpectedMagic() || header.mipCount == 0)
				{
					return false;
				}
				const CookedTextureMipHeader firstMip = reader.Read<CookedTextureMipHeader>();
				return firstMip.dataSize != 0 && firstMip.dataSize <= reader.GetRemainingByteCount();
			});
	}

	static bool CookedShadersArePresent(const std::filesystem::path& shaders, ShaderTarget target)
	{
		const Files::DirectoryReadLock lock(shaders);
		const Files::MappedFile map = lock.Map(Filesystem::GetGlobalShaderMapPath(shaders));
		const Files::MappedFile library = lock.Map(Filesystem::GetCookedShaderLibraryPath(shaders));
		Files::BinarySpanReader entries(map.GetBytes());
		Files::BinarySpanReader code(library.GetBytes());
		const GlobalShaderMapHeader mapHeader = entries.Read<GlobalShaderMapHeader>();
		const CookedShaderLibraryHeader libraryHeader = code.Read<CookedShaderLibraryHeader>();
		const bool bExpectedHeaders = mapHeader.HasExpectedLayout() && libraryHeader.Magic == kCookedShaderLibraryMagic;
		const bool bSameCook = mapHeader.PublicationHash != 0 && mapHeader.PublicationHash == libraryHeader.PublicationHash;
		const bool bHasCode = libraryHeader.RecordCount != 0 && libraryHeader.CodeBlobSizeInBytes != 0;
		const bool bComplete = map.GetBytes().size() == MeasureGlobalShaderMap(mapHeader) && library.GetBytes().size() == MeasureCookedShaderLibrary(libraryHeader);
		if (!bExpectedHeaders || !bSameCook || !bHasCode || !bComplete)
		{
			return false;
		}
		for (std::uint32_t index = 0; index < mapHeader.EntryCount; ++index)
		{
			const GlobalShaderMapEntry entry = entries.Read<GlobalShaderMapEntry>();
			if (entry.Target == target && entry.BinaryFormat == GetShaderBinaryFormat(target))
			{
				return true;
			}
		}
		return false;
	}

	static bool HasPreparedMesh(const Files::DirectoryReadLock& lock, const std::filesystem::path& cooked, const SceneMeshReference& reference)
	{
		const std::filesystem::path meshPath = Paths::CookedResource(Paths::CookedResourceKind::Mesh, reference.meshAssetId, cooked);
		const Files::MappedFile mesh = lock.Map(meshPath);
		return Assets::IsCompleteMesh(mesh.GetBytes(), reference.meshAssetKind);
	}

	bool HasPreparedLevelScene(const std::filesystem::path& cooked, const ProjectLevelCatalogEntry& level)
	{
		try
		{
			const std::filesystem::path sceneAsset = LevelParsing::ReadLevelDescription(level.sourcePath).sceneAsset;
			if (sceneAsset.empty())
			{
				return true;
			}
			const Files::DirectoryReadLock lock(cooked);
			const std::filesystem::path manifestPath = Paths::CookedSceneAsset(sceneAsset, cooked);
			const Files::MappedFile manifest = lock.Map(manifestPath);
			Assets::AssetLoadBudget budget;
			const SceneDesc scene = Assets::ReadScene(manifest.GetBytes(), budget);
			return std::ranges::all_of(
				scene.meshAssetReferences,
				[&lock, &cooked](const SceneMeshReference& reference)
				{
					return HasPreparedMesh(lock, cooked, reference);
				});
		}
		catch (const Diagnostics::Error&)
		{
			return false;
		}
	}

	bool HasPreparedSharedContent(const std::filesystem::path& cooked, std::string_view graphicsApi)
	{
		const ShaderTarget target = GetRuntimeShaderTarget(graphicsApi == "vulkan" ? ShaderBinaryFormat::SpirV : ShaderBinaryFormat::Dxil);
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
