#pragma once

namespace Assets
{
	struct LoadedSceneManifest;
	class CookedAssetAllocationBudget;

	namespace SceneManifestValidator
	{
		void ValidateHeader(const LoadedSceneManifest& manifest);
		void ValidateRecords(const LoadedSceneManifest& manifest, CookedAssetAllocationBudget& budget);
	}
}
