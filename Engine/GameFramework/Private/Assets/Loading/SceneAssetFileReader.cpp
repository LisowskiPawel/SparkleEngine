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
	CookedSceneManifest SceneAssetFileReader::ReadManifest(const std::filesystem::path& sceneAsset, CookedAssetFileSet& files)
	{
		const auto path = Paths::CookedSceneAsset(sceneAsset);
		const auto mapped = files.Map(path);
		try
		{
			return SceneManifestLoader::Decode(mapped.GetBytes(), files.GetAllocationBudget());
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Could not decode scene manifest '{}': {}", path.generic_string(), error.what()));
		}
	}
}
