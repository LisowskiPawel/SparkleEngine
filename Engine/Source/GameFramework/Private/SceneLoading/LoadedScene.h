// One scene asset with everything it references, loaded and ready to install into a world.

#pragma once

#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "Assets/Public/Scene/SceneDesc.h"

#include <memory>
#include <vector>

// Meshes, materials and skeletons are in the order of the description's references.
struct LoadedScene final
{
	SceneDesc description;
	std::vector<std::shared_ptr<const Mesh>> meshes;
	std::vector<MaterialDesc> materials;
	std::vector<SkeletonResource> skeletons;
	std::vector<AnimationClipResource> animations;
};
