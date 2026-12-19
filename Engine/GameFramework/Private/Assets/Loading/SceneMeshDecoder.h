#pragma once

#include "Assets/Public/Cooked/CookedSceneManifest.h"

#include <memory>
#include <span>

struct Mesh;

namespace Assets
{
	struct SceneLoadPackage;
	class CookedAssetFileSet;
	class CookedAssetAllocationBudget;

	void DecodeMeshResources(std::span<const CookedSceneMeshAssetRef> references, CookedAssetFileSet& files, std::span<std::shared_ptr<const Mesh>> resources);
	void AssembleSceneMeshes(const CookedSceneManifest& manifest, SceneLoadPackage& payload, CookedAssetAllocationBudget& budget);
}
