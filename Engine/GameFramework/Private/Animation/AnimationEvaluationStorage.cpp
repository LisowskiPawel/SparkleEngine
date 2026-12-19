#include "Animation/AnimationEvaluationStorage.h"

#include "Animation/SkeletonResource.h"
#include "Animation/AnimationPreviewEvaluator.h"
#include "World/ECS/Components/EditorComponents.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/ECS/EntityRegistry.h"
#include "World/Resources/LevelResources.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ECS
{
	void AnimationEvaluationStorage::Prepare(EntityRegistry& registry, std::vector<AnimationClipResource> clips, const LevelResources& resources)
	{
		BindClips(std::move(clips), resources);
		BindSkinningOutputs(registry);
	}

	void AnimationEvaluationStorage::BindClips(std::vector<AnimationClipResource> clips, const LevelResources& resources)
	{
		m_poseWork.reserve(clips.size());
		for (auto& clip : clips)
		{
			const auto* skeleton = resources.FindSkeleton(clip.targetSkeletonAssetId);
			PoseWorkSlot& work = m_poseWork.emplace_back(PoseWorkSlot{.Clip = std::move(clip), .Skeleton = skeleton});
			if (skeleton)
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
			const auto pose = std::ranges::find_if(
			    m_poseWork,
			    [&](const PoseWorkSlot& work)
			    {
				    const bool bMatchesSkeleton = work.Skeleton && work.Clip.targetSkeletonAssetId == mesh.SkeletonAssetId;
				    return bMatchesSkeleton && work.Clip.sourceInstanceId == source.SourceInstanceId;
			    });
			if (pose != m_poseWork.end())
			{
				registry.Replace(entity, SkinningState{static_cast<std::uint32_t>(pose - m_poseWork.begin())});
			}
		}
	}

	bool AnimationEvaluationStorage::Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds)
	{
		for (auto& work : std::span(m_poseWork).subspan(begin, end - begin))
		{
			const float duration = work.Clip.durationSeconds;
			if (duration > 0.0f)
			{
				work.TimeSeconds = std::fmod(work.TimeSeconds + deltaSeconds, duration);
			}
			if (work.Skeleton && !AnimationPreviewEvaluator::EvaluatePose(work.Clip, *work.Skeleton, work.TimeSeconds, work))
			{
				return false;
			}
		}
		return true;
	}
}
