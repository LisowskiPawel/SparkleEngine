#include "PCH.h"
#include "World/Extraction/Dynamic/RenderSceneDynamicDataExtractor.h"

#include "World/ECS/Components/AnimationComponents.h"
#include "World/ECS/ComponentStorage.h"
#include "World/Extraction/Identity/RenderObjectIdentityMap.h"
#include "World/Extraction/Structural/RenderObjectDeltaExtractor.h"
#include "World/Extraction/WorldExtractionStorage.h"
#include "Animation/AnimationEvaluationStorage.h"
#include "World/Resources/AnimationClipResourceStore.h"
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
	    const AnimationEvaluationStorage& animation,
	    const RenderObjectDeltaExtractor& objects,
	    RenderSceneDynamicData& dynamic)
	{
		const auto poses = animation.GetPoseWork();
		const auto entities = skinningStates.GetEntities();
		const auto states = skinningStates.GetComponents();
		for (std::size_t index = 0; index < states.size(); ++index)
		{
			const std::uint32_t slot = states[index].Pose.Slot;
			if (slot >= poses.size())
			{
				continue;
			}
			const auto object = objects.FindObject(entities[index]);
			if (!object.IsValid())
			{
				continue;
			}
			const auto& pose = poses[slot];
			const auto& clip = pose.Clip.Resource;
			const std::uint32_t jointMatrixOffset = static_cast<std::uint32_t>(dynamic.JointMatrices.size());
			dynamic.JointMatrices.insert(dynamic.JointMatrices.end(), pose.JointMatrices.begin(), pose.JointMatrices.end());

			dynamic.JointMatrixRanges.push_back(
			    RenderJointMatrixRange{
			        .Object = object,
			        .Skeleton = RenderSkeletonAssetHandle(clip.targetSkeletonAssetId),
			        .Animation = RenderAnimationAssetHandle(clip.animationAssetId),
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
