#pragma once

#include "Animation/AnimationClipResource.h"
#include "Assets/Public/Scene/Materials/MaterialDesc.h"
#include "Animation/SkeletonResource.h"

#include <memory>
#include <vector>

struct Mesh;

namespace Assets
{
	struct SceneLoadPackage final
	{
		std::vector<std::shared_ptr<const Mesh>> meshResources;
		std::vector<SkeletonResource> skeletons;
		std::vector<AnimationClipResource> animations;
		std::vector<MaterialDesc> materials;
	};
}
