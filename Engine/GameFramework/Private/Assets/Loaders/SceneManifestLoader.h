#pragma once

#include <filesystem>

namespace Assets
{
	class CookedAssetFileSet;
	struct CookedSceneManifest;

	namespace SceneManifestLoader
	{
		CookedSceneManifest Read(const std::filesystem::path& sceneAsset, const CookedAssetFileSet& files);
	}
}
