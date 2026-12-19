#pragma once

#include "Animation/AnimationClipResource.h"
#include "Assets/Public/Scene/Camera/SceneCameraEntry.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Animation/SkeletonResource.h"
#include "Assets/Public/Cooked/CookedSceneMetadataRecords.h"
#include "World/SceneMeshInstanceData.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct Mesh;

namespace Assets
{
	struct SceneLoadPackage final
	{
		std::size_t authoredLightCount = 0;
		std::size_t activeCamera = 0;
		std::optional<SceneSkyDesc> sky;
		std::vector<std::shared_ptr<const Mesh>> meshResources;
		std::vector<ECS::SceneMeshInstanceData> meshes;
		std::vector<SceneMeshInstanceGroupData> meshInstanceGroups;
		std::vector<SceneCameraEntry> cameras;
		std::vector<SceneLightDesc> lights;
		std::vector<SkeletonResource> skeletons;
		std::vector<AnimationClipResource> animations;
		std::vector<MaterialDesc> materials;
		std::vector<CookedAssetId> materialSources;
		std::vector<std::filesystem::path> texturePaths;
		std::vector<std::string> materialVariantNames;
		std::vector<CookedSceneMaterialVariantMappingRecord> materialVariantMappings;
	};
}
