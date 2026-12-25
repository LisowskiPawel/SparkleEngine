// Holds one source scene after import, before it is cooked.

#pragma once

#include "SourceImporters/Public/Types/ImportedAnimation.h"
#include "SourceImporters/Public/Types/ImportedGeometry.h"
#include "SourceImporters/Public/Types/ImportedMaterial.h"
#include "SourceImporters/Public/Types/ImportedSkin.h"
#include "SourceImporters/Public/Types/ImportedSceneIndices.h"
#include "SourceImporters/Public/Types/SourceFileDependency.h"
#include "Assets/Public/Scene/SceneDesc.h"

#include <optional>
#include <vector>
#include <utility>

struct ImportedScene
{
	std::vector<ImportedMeshPrimitive> meshPrimitives;
	std::vector<SceneInstanceDesc> meshInstances;
	std::vector<CameraDesc> cameras;
	std::vector<SceneLightDesc> lights;
	std::optional<ImportedAnimationClip> animation;
	std::vector<ImportedMaterial> materials;
	std::vector<ImportedSkeleton> skeletons;
	std::vector<SourceFileDependency> sourceFiles;

	bool HasSupportedContent() const noexcept;

	// Poses the camera from its world transform; roll and scale are not part of a camera description.
	void AppendCamera(CameraDesc camera, DirectX::FXMMATRIX worldTransform);
	ImportedMeshPrimitiveIndex AppendMeshPrimitive(ImportedMeshGeometry geometry, std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex);
	ImportedMeshPrimitiveIndex FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept;
	ImportedSkeletonIndex FindSkeletonForSourceSkin(std::uint32_t sourceSkinIndex) const noexcept;
	std::pair<ImportedSkeletonIndex, std::uint32_t> FindSkeletonJointForNode(std::uint32_t sourceNodeIndex) const noexcept;
};
