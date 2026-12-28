// One scene asset with everything it references, loaded and ready to install into a world.

#pragma once

#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "Assets/Public/Scene/SceneDesc.h"
#include "Core/Public/Files/DirectoryReadLock.h"

#include <TaskScheduler.h>
#include <filesystem>
#include <memory>
#include <vector>

// Meshes, materials and skeletons are in the order of the description's references.
struct LoadedScene final
{
	SceneDesc Description;
	std::vector<std::shared_ptr<const Mesh>> Meshes;
	std::vector<MaterialDesc> Materials;
	std::vector<SkeletonResource> Skeletons;
	std::vector<AnimationClipResource> Animations;
};

SceneDesc LoadSceneDescription(const Files::DirectoryReadLock& files, const std::filesystem::path& sceneAsset);

// Loads the meshes, materials, skeletons and animations the scene's description references. The caller must be a thread of
// the lane, or the lane null.
void LoadSceneResources(enki::TaskScheduler* ioLane, const Files::DirectoryReadLock& files, LoadedScene& scene);
