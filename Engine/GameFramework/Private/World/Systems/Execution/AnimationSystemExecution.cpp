#include "PCH.h"

#include "AnimationSystemExecution.h"

#include "Animation/AnimationEvaluationStorage.h"
#include "Animation/AnimationPreviewEvaluator.h"
#include "World/Resources/AnimationClipResourceStore.h"

#include <algorithm>
#include <cmath>

namespace ECS
{
	AnimationSystemExecution::AnimationSystemExecution(AnimationEvaluationStorage& output, float deltaSeconds) :
	    m_evaluation(output),
	    m_deltaSeconds((std::max) (0.0f, deltaSeconds))
	{
	}

	std::uint32_t AnimationSystemExecution::GetAnimationCount() const noexcept
	{
		return static_cast<std::uint32_t>(m_evaluation.GetPoseWork().size());
	}

	static void AdvancePlayback(AnimationState& playback, float duration, float deltaSeconds)
	{
		if (playback.bPlaying && duration > 0.0f)
		{
			const float time = playback.TimeSeconds + deltaSeconds * playback.PlaybackRate;
			playback.TimeSeconds = playback.bLooping ? std::fmod(time, duration) : (std::min) (time, duration);
		}
	}

	bool AnimationSystemExecution::Run(std::uint32_t begin, std::uint32_t end)
	{
		for (auto& work : m_evaluation.GetPoseWork().subspan(begin, end - begin))
		{
			const auto& clip = work.Clip;
			AdvancePlayback(work.Playback, clip.Resource.durationSeconds, m_deltaSeconds);
			if (clip.Skeleton && !AnimationPreviewEvaluator::EvaluatePose(clip.Resource, *clip.Skeleton, work.Playback.TimeSeconds, work))
			{
				return false;
			}
		}
		return true;
	}
}
