#pragma once

#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"

#include <filesystem>
#include <span>

namespace Assets
{
	struct CookedSceneManifest;
	class CookedAssetFileSet;

	namespace SceneAssetFileReader
	{
		CookedSceneManifest ReadManifest(const std::filesystem::path& sceneAsset, CookedAssetFileSet& files);
	}
}
