#include "PCH.h"
#include "World/Extraction/Dynamic/RenderSceneDynamicDataExtractor.h"

#include "World/ECS/Components/AnimationComponents.h"
#include "World/ECS/ComponentStorage.h"
#include "World/Extraction/Identity/RenderObjectIdentityMap.h"
#include "World/Extraction/Structural/RenderObjectDeltaExtractor.h"
#include "World/Extraction/WorldExtractionStorage.h"
#include "Animation/AnimationEvaluationStorage.h"
#include "World/Resources/SkeletonResourceStore.h"
#include "World/WorldReadView.h"

#include <algorithm>
#include <cstring>

namespace ECS
{
	void RenderSceneDynamicDataExtractor::BeginScene() noexcept
	{
		m_publishedObjects.clear();
		m_currentObjects.clear();
	}

	void RenderSceneDynamicDataExtractor::ExtractObjects(std::span<const WorldExtractionStorage::MeshSlot> meshes, const RenderObjectDeltaExtractor& objects, RenderSceneDynamicData& dynamic)
	{
		m_currentObjects.clear();
		m_currentObjects.reserve(meshes.size());
		for (const WorldExtractionStorage::MeshSlot& mesh : meshes)
		{
			m_currentObjects.push_back({objects.FindObject(mesh.Entity), mesh.WorldMatrix, mesh.WorldInverseTranspose, mesh.bVisible});
		}

		std::sort(m_currentObjects.begin(), m_currentObjects.end(), [](const RenderObjectDynamicData& left, const RenderObjectDynamicData& right) { return left.Object < right.Object; });

		dynamic.Objects.reserve(m_currentObjects.size());
		std::size_t publishedIndex = 0u;
		for (const RenderObjectDynamicData& object : m_currentObjects)
		{
			while (publishedIndex < m_publishedObjects.size() && m_publishedObjects[publishedIndex].Object < object.Object)
			{
				++publishedIndex;
			}

			const bool bUnchangedObject = publishedIndex < m_publishedObjects.size() && m_publishedObjects[publishedIndex].Object == object.Object;
			const bool bUnchanged = bUnchangedObject && (HasSameObjectData(m_publishedObjects[publishedIndex], object));

			if (!bUnchanged)
			{
				dynamic.Objects.push_back(object);
			}
		}

		m_publishedObjects.swap(m_currentObjects);
	}

	bool RenderSceneDynamicDataExtractor::HasSameObjectData(const RenderObjectDynamicData& left, const RenderObjectDynamicData& right) noexcept
	{
		if (left.bVisible != right.bVisible)
		{
			return false;
		}
		const bool bSameWorldMatrix = std::memcmp(&left.WorldMatrix, &right.WorldMatrix, sizeof(left.WorldMatrix)) == 0;
		return bSameWorldMatrix && std::memcmp(&left.WorldInverseTranspose, &right.WorldInverseTranspose, sizeof(left.WorldInverseTranspose)) == 0;
	}

	void RenderSceneDynamicDataExtractor::ExtractSkinning(
	    const ComponentStorage<SkinningState>& skinningStates,
	    const ComponentStorage<AnimationState>& animationStates,
	    const AnimationEvaluationStorage& animation,
	    const SkeletonResourceStore& skeletons,
	    std::span<const WorldExtractionStorage::MeshSlot> meshes,
	    const RenderObjectDeltaExtractor& objects,
	    RenderSceneDynamicData& dynamic)
	{
		const auto poses = animation.GetPoseWork();
		for (const WorldExtractionStorage::MeshSlot& mesh : meshes)
		{
			const SkinningState* skinning = skinningStates.Get(mesh.Entity);
			if (skinning == nullptr || !skinning->Pose.IsValid())
			{
				continue;
			}
			if (skinning->Pose.Slot >= poses.size())
			{
				continue;
			}

			const AnimationEvaluationStorage::PoseWorkSlot& pose = poses[skinning->Pose.Slot];
			const SkeletonResource* skeleton = skeletons.Find(skinning->SkeletonAssetId);
			const AnimationState* playback = animationStates.Get(pose.Entity);
			const std::uint32_t jointMatrixOffset = static_cast<std::uint32_t>(dynamic.JointMatrices.size());
			dynamic.JointMatrices.insert(dynamic.JointMatrices.end(), pose.JointMatrices.begin(), pose.JointMatrices.end());

			dynamic.JointMatrixRanges.push_back(
			    RenderJointMatrixRange{
			        .Object = objects.FindObject(mesh.Entity),
			        .Skeleton = skeleton != nullptr ? RenderSkeletonAssetHandle(skinning->SkeletonAssetId) : RenderSkeletonAssetHandle{},
			        .Animation = playback != nullptr ? RenderAnimationAssetHandle(playback->AnimationAssetId) : RenderAnimationAssetHandle{},
			        .JointMatrixOffset = jointMatrixOffset,
			        .JointMatrixCount = static_cast<std::uint32_t>(pose.JointMatrices.size())});
		}
		std::sort(dynamic.JointMatrixRanges.begin(), dynamic.JointMatrixRanges.end(), [](const RenderJointMatrixRange& lhs, const RenderJointMatrixRange& rhs) { return lhs.Object < rhs.Object; });
	}

	void RenderSceneDynamicDataExtractor::ExtractLights(const WorldReadView& readView, RenderObjectIdentityMap& identities, RenderSceneDynamicData& dynamic)
	{
		dynamic.Lights.reserve(readView.GetLights().size());
		for (const WorldLightReadData& light : readView.GetLights())
		{
			dynamic.Lights.push_back({identities.Resolve(light.Entity), light.Description});
		}
		std::sort(dynamic.Lights.begin(), dynamic.Lights.end(), [](const RenderLightData& left, const RenderLightData& right) { return left.Object < right.Object; });
	}
}
