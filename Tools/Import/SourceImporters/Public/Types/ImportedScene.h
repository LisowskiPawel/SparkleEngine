#pragma once

#include "ImportedCamera.h"
#include "ImportedAnimation.h"
#include "ImportedGeometry.h"
#include "ImportedLight.h"
#include "ImportedMaterial.h"
#include "ImportedMaterialVariant.h"
#include "ImportedSkin.h"
#include "SourceFileDependency.h"

#include <filesystem>
#include <optional>
#include <vector>
#include <utility>

struct ImportedScene
{
	std::vector<ImportedMeshPrimitive> meshPrimitives;
	std::vector<ImportedMeshInstance> meshInstances;
	std::vector<ImportedMeshInstanceGroup> meshInstanceGroups;
	std::vector<ImportedCamera> cameras;
	std::vector<ImportedLight> lights;
	std::optional<ImportedAnimationClip> animation;
	std::vector<ImportedMaterial> materials;
	std::vector<ImportedMaterialVariant> materialVariants;
	std::vector<ImportedMaterialVariantMapping> materialVariantMappings;
	std::vector<ImportedSkeleton> skeletons;
	std::vector<SourceFileDependency> sourceFiles;

	bool HasSupportedContent() const noexcept;

	ImportedMeshPrimitiveIndex FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept;
	ImportedSkeletonIndex FindSkeletonForSourceSkin(std::uint32_t sourceSkinIndex) const noexcept;
	std::pair<ImportedSkeletonIndex, std::uint32_t> FindSkeletonJointForNode(std::uint32_t sourceNodeIndex) const noexcept;
};
