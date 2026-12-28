// Determines whether a level can open or needs source files or cooked content.

#include "Levels/LevelReadiness.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Assets/Public/Cooked/DefaultTexture.h"
#include "Assets/Public/Level/LevelDocument.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinarySpanReader.h"
#include "Core/Public/Files/DirectoryReadLock.h"
#include "RHI/Public/Shaders/GlobalShaderMapFormat.h"
#include "Levels/LevelCatalog.h"

#include <algorithm>

using Paths::CookedResourceKind;

static bool CookedTexturesArePresent(const std::filesystem::path& textures)
{
	const Files::DirectoryReadLock lock(textures / "Defaults");
	const bool bCookedTexturesArePresent = std::ranges::all_of(
		DefaultTexturePaths,
		[&textures](const char* texture)
		{
			const bool bIsRegularFile = std::filesystem::is_regular_file(textures / texture);
			return bIsRegularFile;
		});
	return bCookedTexturesArePresent;
}

static bool CookedShadersArePresent(const std::filesystem::path& shaders, ShaderTarget target)
{
	const Files::DirectoryReadLock lock(shaders);
	const Files::MappedFile map = lock.Map(shaders / kGlobalShaderMapFileName);
	Files::BinarySpanReader reader(map.GetBytes());
	const GlobalShaderMapHeader header = reader.Read<GlobalShaderMapHeader>();
	const bool bHasExpectedLayout = header.HasExpectedLayout();
	if (!bHasExpectedLayout)
	{
		return false;
	}

	for (std::uint32_t index = 0; index < header.EntryCount; ++index)
	{
		const bool bGlobalShaderMapEntryMatches = reader.Read<GlobalShaderMapEntry>().Target == target;
		if (bGlobalShaderMapEntryMatches)
		{
			return true;
		}
	}

	return false;
}

static bool HasPreparedMesh(const Files::DirectoryReadLock& lock, const std::filesystem::path& cooked, const SceneMeshReference& reference)
{
	const std::filesystem::path meshPath = Paths::CookedResource(CookedResourceKind::Mesh, reference.MeshAssetId, cooked);
	const Files::MappedFile mesh = lock.Map(meshPath);
	const auto& bytes = mesh.GetBytes();
	const bool bPreparedMesh = Assets::IsCompleteMesh(bytes, reference.MeshAssetKind);
	return bPreparedMesh;
}

bool HasPreparedLevelScene(const std::filesystem::path& cooked, const LauncherLevel& level)
{
	try
	{
		const std::filesystem::path sceneAsset = LevelParsing::ReadLevelDescription(level.SourcePath).SceneAsset;
		const bool bSceneAssetEmpty = sceneAsset.empty();
		if (bSceneAssetEmpty)
		{
			return true;
		}

		const Files::DirectoryReadLock lock(cooked);
		const std::filesystem::path manifestPath = Paths::CookedSceneAsset(sceneAsset, cooked);
		const Files::MappedFile manifest = lock.Map(manifestPath);
		const auto& bytes = manifest.GetBytes();
		const SceneDesc scene = Assets::ReadScene(bytes);

		const bool bPreparedLevelScene = std::ranges::all_of(
			scene.MeshAssetReferences,
			[&lock, &cooked](const SceneMeshReference& reference)
			{
				const bool bHasPreparedMesh = HasPreparedMesh(lock, cooked, reference);
				return bHasPreparedMesh;
			});
		return bPreparedLevelScene;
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
		const bool bPreparedSharedContent = CookedTexturesArePresent(cooked / "Textures") && CookedShadersArePresent(cooked / "Shaders", target);
		return bPreparedSharedContent;
	}
	catch (const Diagnostics::Error&)
	{
		return false;
	}
}

LevelStatus GetLevelStatus(const LauncherLevel& level, const std::filesystem::path& cooked, bool bSharedContentReady, bool bCanSync)
{
	LevelStatus status{bCanSync ? LevelReadiness::CookRequired : LevelReadiness::Unavailable};
	if (bCanSync)
	{
		for (const AssetPack& pack : level.AssetPacks)
		{
			if (pack.bMissing)
			{
				status.Readiness = LevelReadiness::SyncRequired;
				status.bNeedsLocalFiles |= pack.bLocal;
				status.DownloadBytes += pack.bLocal ? 0 : pack.DownloadBytes;
			}
		}
	}

	const bool bInstalled = status.Readiness != LevelReadiness::SyncRequired && bSharedContentReady;
	const bool bReadyToLaunch = bInstalled && HasPreparedLevelScene(cooked, level);
	if (bReadyToLaunch)
	{
		status.Readiness = LevelReadiness::Ready;
	}

	return status;
}
