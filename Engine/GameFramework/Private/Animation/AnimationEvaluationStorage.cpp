#include "PCH.h"

#include "Animation/AnimationEvaluationStorage.h"

#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/EntityRegistry.h"
#include "World/Resources/SkeletonResourceStore.h"

#include <algorithm>

namespace ECS
{
	void AnimationEvaluationStorage::Prepare(EntityRegistry& registry, const AnimationClipResourceStore& clips, const SkeletonResourceStore& skeletons)
	{
		BuildPoseWork(registry, clips);
		BindSkinningOutputs(registry, skeletons);
	}

	void AnimationEvaluationStorage::BuildPoseWork(const EntityRegistry& registry, const AnimationClipResourceStore& clips)
	{
		const ComponentStorage<AnimationState>& animations = registry.GetStorage<AnimationState>();
		std::vector<std::pair<EntityId, AnimationResourceHandle>> ordered;
		ordered.reserve(animations.GetEntities().size());
		for (std::size_t index = 0; index < animations.GetEntities().size(); ++index)
		{
			ordered.emplace_back(animations.GetEntities()[index], animations.GetComponents()[index].Resource);
		}
		std::sort(ordered.begin(), ordered.end(), [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });

		for (const auto& [entity, clipHandle] : ordered)
		{
			const BoundAnimationClip* clip = clips.Resolve(clipHandle);
			if (clip == nullptr)
			{
				continue;
			}

			AppendPoseWork(entity, clipHandle, *clip);
		}
	}

	void AnimationEvaluationStorage::AppendPoseWork(EntityId entity, AnimationResourceHandle clipHandle, const BoundAnimationClip& clip)
	{
		const SkeletonResource* skeleton = clip.Skeleton;
		if (skeleton == nullptr)
		{
			return;
		}

		PoseWorkSlot work{.Entity = entity, .Clip = clipHandle, .Skeleton = clip.Skeleton, .SourceInstanceId = clip.Resource.sourceInstanceId};
		const std::size_t jointCount = skeleton->joints.size();
		work.Context = std::make_unique<ozz::animation::SamplingJob::Context>(skeleton->evaluation.num_joints());
		work.LocalTransforms.resize(skeleton->evaluation.num_soa_joints());
		work.ModelSpaceTransforms.resize(skeleton->evaluation.num_joints());
		work.JointMatrices.resize(jointCount);
		m_poseWork.push_back(std::move(work));
	}

	void AnimationEvaluationStorage::BindSkinningOutputs(EntityRegistry& registry, const SkeletonResourceStore& skeletons)
	{
		const ComponentStorage<SkinningState>& skinnedMeshes = registry.GetStorage<SkinningState>();
		for (std::size_t index = 0; index < skinnedMeshes.GetEntities().size(); ++index)
		{
			SkinningState updated = skinnedMeshes.GetComponents()[index];
			updated.Pose = {};
			const SkeletonResource* skeleton = skeletons.Find(updated.SkeletonAssetId);
			const MeshSourceIdentity* targetIdentity = registry.Get<MeshSourceIdentity>(skinnedMeshes.GetEntities()[index]);
			for (std::uint32_t poseIndex = 0; poseIndex < m_poseWork.size(); ++poseIndex)
			{
				const PoseWorkSlot& work = m_poseWork[poseIndex];
				const bool bMatchingInstance = targetIdentity != nullptr && work.SourceInstanceId == targetIdentity->SourceInstanceId;
				const bool bMatchingTarget = bMatchingInstance && work.Skeleton == skeleton;

				if (bMatchingTarget)
				{
					updated.Pose = PoseSlotHandle{poseIndex};
					break;
				}
			}
			registry.Replace(skinnedMeshes.GetEntities()[index], updated);
		}
	}
}
