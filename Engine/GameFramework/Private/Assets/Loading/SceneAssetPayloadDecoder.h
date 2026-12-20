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

	void DecodeSceneMetadata(const CookedSceneManifest& manifest, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget, bool bImportLights, SceneLoadPackage& payload);
}
