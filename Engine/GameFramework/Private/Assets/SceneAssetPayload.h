#pragma once

#include "Animation/AnimationClipResource.h"
#include "Scene/Camera/SceneCameraEntry.h"
#include "Scene/Lighting/SceneLightDesc.h"
#include "Scene/Materials/MaterialDesc.h"
#include "Animation/SkeletonResource.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneMetadataRecords.h"
#include "World/SceneMeshInstanceData.h"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

class Mesh;

struct SceneAssetPayload final
{
	std::vector<std::shared_ptr<const Mesh>> meshResources;
	std::vector<ECS::SceneMeshInstanceData> meshes;
	std::vector<SceneMeshInstanceGroupData> meshInstanceGroups;
	std::vector<SceneCameraEntry> cameras;
	std::vector<SceneLightDesc> lights;
	std::vector<SkeletonResource> skeletons;
	std::vector<AnimationClipResource> animations;
	std::vector<MaterialDesc> materials;
	std::vector<Assets::CookedAssetId> materialSources;
	std::vector<std::filesystem::path> texturePaths;
	std::vector<std::string> materialVariantNames;
	std::vector<Assets::CookedSceneMaterialVariantMappingRecord> materialVariantMappings;
};
