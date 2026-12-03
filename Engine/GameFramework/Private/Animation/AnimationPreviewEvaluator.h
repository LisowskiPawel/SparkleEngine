#pragma once

#include "Animation/AnimationEvaluationStorage.h"

namespace AnimationPreviewEvaluator
{
	bool EvaluatePose(const AnimationClipResource& clip, const SkeletonResource& skeleton, float timeSeconds, ECS::AnimationEvaluationStorage::PoseWorkSlot& output);
}
