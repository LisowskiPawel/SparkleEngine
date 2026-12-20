#include "PCH.h"

#include "Assets/Loaders/SceneManifestLoader.h"

#include "Assets/Public/Cooked/CookedSceneManifest.h"
#include "Assets/Public/Publication/FileSetPublication.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include <format>

namespace Assets
{
	CookedSceneManifest SceneManifestLoader::Read(const std::filesystem::path& sceneAsset, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget)
	{
		const auto path = Paths::CookedSceneAsset(sceneAsset);
		const auto mapped = files.Map(path);
		try
		{
			return ReadCookedSceneManifest(mapped.GetBytes(), budget);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("Could not decode scene manifest '{}': {}", path.generic_string(), error.what()));
		}
	}
}
