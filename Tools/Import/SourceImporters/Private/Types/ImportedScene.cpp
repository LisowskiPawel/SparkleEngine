// Holds one source scene after import, before it is cooked.

#include "SourceImporters/Public/Types/ImportedScene.h"
#include "Assets/Public/Scene/Transform.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <utility>

void ImportedScene::AppendCamera(CameraDesc camera, DirectX::FXMMATRIX worldTransform)
{
	const Transform pose(worldTransform);
	const DirectX::XMFLOAT3 rotationEuler = pose.GetRotationEuler();
	camera.position = pose.GetTranslation();
	camera.yawRadians = rotationEuler.y;
	camera.pitchRadians = rotationEuler.x;
	cameras.push_back(std::move(camera));
}

// The cooked mesh writer and manifest reject streams and record counts beyond their 32-bit index range.
ImportedMeshPrimitiveIndex ImportedScene::AppendMeshPrimitive(ImportedMeshGeometry geometry, std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex)
{
	meshPrimitives.emplace_back(std::move(geometry), sourceMeshIndex, sourcePrimitiveIndex);
	return static_cast<ImportedMeshPrimitiveIndex>(meshPrimitives.size() - 1);
}

ImportedMeshPrimitiveIndex ImportedScene::FindMeshPrimitive(std::uint32_t sourceMeshIndex, std::uint32_t sourcePrimitiveIndex) const noexcept
{
	const auto found = std::ranges::find_if(
		meshPrimitives,
		[sourceMeshIndex, sourcePrimitiveIndex](const ImportedMeshPrimitive& primitive)
		{
			return primitive.sourceMeshIndex == sourceMeshIndex && primitive.sourcePrimitiveIndex == sourcePrimitiveIndex;
		});
	return found == meshPrimitives.end() ? kInvalidImportedMeshPrimitiveIndex : static_cast<ImportedMeshPrimitiveIndex>(found - meshPrimitives.begin());
}

ImportedSkeletonIndex ImportedScene::FindSkeletonForSourceSkin(std::uint32_t sourceSkinIndex) const noexcept
{
	const auto found = std::ranges::find(skeletons, sourceSkinIndex, &ImportedSkeleton::sourceSkinIndex);
	return found == skeletons.end() ? kInvalidImportedSkeletonIndex : static_cast<ImportedSkeletonIndex>(found - skeletons.begin());
}

std::pair<ImportedSkeletonIndex, std::uint32_t> ImportedScene::FindSkeletonJointForNode(std::uint32_t sourceNodeIndex) const noexcept
{
	for (std::size_t skeletonIndex = 0; skeletonIndex < skeletons.size(); ++skeletonIndex)
	{
		const auto& joints = skeletons[skeletonIndex].joints;
		const auto joint = std::ranges::find(joints, sourceNodeIndex, &ImportedJoint::sourceNodeIndex);
		if (joint != joints.end())
		{
			return {static_cast<ImportedSkeletonIndex>(skeletonIndex), static_cast<std::uint32_t>(joint - joints.begin())};
		}
	}

	return {kInvalidImportedSkeletonIndex, 0};
}

bool ImportedScene::HasSupportedContent() const noexcept
{
	if (meshPrimitives.empty() != meshInstances.empty())
	{
		return false;
	}

	const bool bGeometryOrCamera = !meshPrimitives.empty() || !cameras.empty();
	const bool bLightOrAnimation = !lights.empty() || animation.has_value();
	return bGeometryOrCamera || bLightOrAnimation;
}
