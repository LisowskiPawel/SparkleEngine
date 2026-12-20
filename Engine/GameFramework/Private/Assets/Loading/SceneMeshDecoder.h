#pragma once

#include "Assets/Public/Cooked/CookedSceneManifest.h"

#include <memory>
#include <span>

struct Mesh;

namespace Files
{
	class FileSetReadScope;
}

namespace Assets
{
	struct SceneLoadPackage;
	class CookedAssetAllocationBudget;

	void DecodeMeshResources(
		std::span<const CookedSceneMeshAssetRef> references,
		const Files::FileSetReadScope& files,
		CookedAssetAllocationBudget& budget,
		std::span<std::shared_ptr<const Mesh>> resources);
	void AssembleSceneMeshes(const CookedSceneManifest& manifest, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget);
}
