#pragma once

namespace Files
{
	class FileSetReadScope;
}

namespace Assets
{
	struct SceneLoadPackage;
	struct CookedSceneManifest;
	class CookedAssetAllocationBudget;

	void DecodeSceneResources(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, SceneLoadPackage& payload);
}
