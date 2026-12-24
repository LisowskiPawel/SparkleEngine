#pragma once

#include "SourceImporters/Public/Types/ImportedAnimation.h"
#include "SourceImporters/Public/Types/ImportedGeometry.h"
#include "SourceImporters/Public/Types/ImportedMaterial.h"
#include "SourceImporters/Public/Types/ImportedSkin.h"
#include "SourceImporters/Public/Types/ImportedSceneIndices.h"
#include "SourceImporters/Public/Types/SourceFileDependency.h"
#include "Assets/Public/Cooked/CookedSceneManifest.h"

#include <optional>
#include <vector>
#include <utility>

struct ImportedScene
{
	std::vector<ImportedMeshPrimitive> meshPrimitives;
	std::vector<Assets::CookedSceneInstanceRecord> meshInstances;
	std::vector<Assets::CookedSceneCameraRecord> cameras;
	std::vector<Assets::CookedSceneLightRecord> lights;
	std::optional<ImportedAnimationClip> animation;
	std::vector<ImportedMaterial> materials;
	std::vector<ImportedSkeleton> skeletons;
	std::vector<SourceFileDependency> sourceFiles;

	bool HasSupportedContent() const noexcept;

	ImportedMeshPrimitiveIndex AppendMeshPrimitive(ImportedMeshGeometry geometry, std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex);
	ImportedMeshPrimitiveIndex FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept;
	ImportedSkeletonIndex FindSkeletonForSourceSkin(std::uint32_t sourceSkinIndex) const noexcept;
	std::pair<ImportedSkeletonIndex, std::uint32_t> FindSkeletonJointForNode(std::uint32_t sourceNodeIndex) const noexcept;
};
