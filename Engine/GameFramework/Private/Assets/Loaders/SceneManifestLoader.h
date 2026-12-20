#pragma once

#include <filesystem>

namespace Files
{
	class FileSetReadScope;
}

namespace Assets
{
	class CookedAssetAllocationBudget;
	struct CookedSceneManifest;

	namespace SceneManifestLoader
	{
		CookedSceneManifest Read(const std::filesystem::path& sceneAsset, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget);
	}
}
