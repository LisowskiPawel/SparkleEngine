#include "PCH.h"

#include "Assets/Loading/SceneAssetFileReader.h"

#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"
#include "Assets/Loaders/CookedAssetFileSet.h"
#include "Assets/Loaders/SceneManifestLoader.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

#include <format>

namespace Assets
{
	void SceneAssetFileReader::ReadMeshes(std::span<const CookedSceneMeshAssetRef> references, CookedAssetFileSet& files)
	{
		for (const auto& reference : references)
		{
			files.Read(Paths::CookedMeshAsset(reference.meshAssetId));
		}
	}

	void SceneAssetFileReader::ReadMetadata(const CookedSceneManifest& manifest, CookedAssetFileSet& files)
	{
		for (const auto& reference : manifest.materialAssetReferences)
		{
			files.Read(Paths::CookedMaterialAsset(reference));
		}
		for (const auto& reference : manifest.skeletonRefs)
		{
			files.Read(Paths::CookedSkeletonAsset(reference));
		}
		for (const auto& reference : manifest.animationReferences)
		{
			files.Read(Paths::CookedAnimationAsset(reference.animationAssetId));
		}
	}

	CookedSceneManifest SceneAssetFileReader::ReadManifest(const std::filesystem::path& sceneAsset, CookedAssetFileSet& files)
	{
		const auto path = Paths::CookedSceneAsset(sceneAsset);
		files.Read(path);
		try
		{
			auto manifest = SceneManifestLoader::Decode(files.Get(path), files.GetAllocationBudget());
			files.Release(path);
			return manifest;
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Could not decode scene manifest '{}': {}", path.generic_string(), error.what()));
		}
	}
}
