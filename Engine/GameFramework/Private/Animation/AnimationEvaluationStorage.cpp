#include "PCH.h"

#include "Animation/AnimationEvaluationStorage.h"

#include "Animation/SkeletonResource.h"
#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/EntityRegistry.h"
#include "World/Resources/AnimationClipResourceStore.h"

#include <algorithm>

namespace ECS
{
	void AnimationEvaluationStorage::Prepare(EntityRegistry& registry, const AnimationClipResourceStore& clips)
	{
		BuildPoseWork(registry.EditAnimationStates(), clips);
		BindSkinningOutputs(registry);
	}

	void AnimationEvaluationStorage::BuildPoseWork(std::span<AnimationState> playbacks, const AnimationClipResourceStore& clips)
	{
		// Installation appends these components in manifest order and seals the structure before evaluation.
		m_poseWork.reserve(playbacks.size());
		for (AnimationState& playback : playbacks)
		{
			const auto& clip = *clips.Resolve(playback.Resource);
			PoseWorkSlot& work = m_poseWork.emplace_back(PoseWorkSlot{.Playback = playback, .Clip = clip});
			if (const SkeletonResource* skeleton = clip.Skeleton)
			{
				work.Context = std::make_unique<ozz::animation::SamplingJob::Context>(skeleton->evaluation.num_joints());
				work.LocalTransforms.resize(skeleton->evaluation.num_soa_joints());
				work.ModelSpaceTransforms.resize(skeleton->evaluation.num_joints());
				work.JointMatrices.resize(skeleton->joints.size());
			}
		}
	}

	void AnimationEvaluationStorage::BindSkinningOutputs(EntityRegistry& registry)
	{
		for (EntityId entity : registry.GetStorage<SkinningState>().GetEntities())
		{
			const auto& mesh = *registry.Get<MeshInstance>(entity);
			const auto& source = *registry.Get<MeshSourceIdentity>(entity);
			const auto pose = std::ranges::find_if(m_poseWork, [&](const PoseWorkSlot& work)
			{
				return work.Clip.Skeleton && work.Clip.Resource.targetSkeletonAssetId == mesh.SkeletonAssetId && work.Clip.Resource.sourceInstanceId == source.SourceInstanceId;
			});
			if (pose != m_poseWork.end())
			{
				registry.Replace(entity, SkinningState{PoseSlotHandle{static_cast<std::uint32_t>(pose - m_poseWork.begin())}});
			}
		}
	}
}
