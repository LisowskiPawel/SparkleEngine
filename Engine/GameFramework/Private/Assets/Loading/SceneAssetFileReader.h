#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"

#include <filesystem>
#include <span>

namespace Assets
{
	struct LoadedSceneManifest;
	class CookedAssetFileSet;

	namespace SceneAssetFileReader
	{
		LoadedSceneManifest ReadManifest(const std::filesystem::path& sceneAsset, CookedAssetFileSet& files);
		void ReadMeshes(std::span<const CookedSceneMeshAssetRef> references, CookedAssetFileSet& files);
		void ReadMetadata(const LoadedSceneManifest& manifest, CookedAssetFileSet& files);
	}
}
