#pragma once

#include "SourceImporters/Public/Types/ImportedAnimation.h"

#include <ozz/animation/offline/raw_animation.h>

namespace AnimationPreviewBaker
{
	std::size_t BakeTrack(const ImportedAnimationChannel& channel, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track);
}
