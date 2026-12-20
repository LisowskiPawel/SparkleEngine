#pragma once

#include "Types/ImportedAnimation.h"

#include <ozz/animation/offline/raw_animation.h>

namespace AnimationPreviewBaker
{
	std::size_t BakeTrack(const ImportedAnimationSampler& sampler, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track);
}
