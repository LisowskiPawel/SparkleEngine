#pragma once

#include "ImportedAnimation.h"
#include "ImportedGeometry.h"
#include "ImportedMaterial.h"
#include "ImportedSkin.h"
#include "ImportedSceneIndices.h"
#include "SourceFileDependency.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"

#include <optional>
#include <vector>
#include <utility>

struct ImportedScene
{
	std::vector<ImportedMeshPrimitive> meshPrimitives;
	std::vector<Assets::CookedSceneInstanceRecord> meshInstances;
	std::vector<Assets::CookedSceneInstanceGroupRecord> meshInstanceGroups;
	std::vector<Assets::CookedSceneCameraRecord> cameras;
	std::vector<Assets::CookedSceneLightRecord> lights;
	std::optional<ImportedAnimationClip> animation;
	std::vector<ImportedMaterial> materials;
	std::vector<Assets::CookedSceneMaterialVariantRecord> materialVariants;
	std::vector<Assets::CookedSceneMaterialVariantMappingRecord> materialVariantMappings;
	std::vector<ImportedSkeleton> skeletons;
	std::vector<SourceFileDependency> sourceFiles;

	bool HasSupportedContent() const noexcept;

	ImportedMeshPrimitiveIndex AppendMeshPrimitive(ImportedMeshGeometry geometry, std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex);
	ImportedMeshPrimitiveIndex FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept;
	ImportedSkeletonIndex FindSkeletonForSourceSkin(std::uint32_t sourceSkinIndex) const noexcept;
	std::pair<ImportedSkeletonIndex, std::uint32_t> FindSkeletonJointForNode(std::uint32_t sourceNodeIndex) const noexcept;
};
