#pragma once

#include "Assets/Cooked/LoadedSceneManifest.h"

#include <memory>
#include <span>

class Mesh;
struct SceneAssetPayload;

namespace Assets
{
	class CookedAssetFileSet;
	class CookedAssetAllocationBudget;

	void DecodeMeshResources(std::span<const CookedSceneMeshAssetRef> references, CookedAssetFileSet& files, std::span<std::shared_ptr<const Mesh>> resources);
	void AssembleSceneMeshes(const LoadedSceneManifest& manifest, SceneAssetPayload& payload, CookedAssetAllocationBudget& budget);
}
