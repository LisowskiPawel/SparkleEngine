// Bakes an imported animation channel into the keys preview playback evaluates.

#pragma once

#include "SourceImporters/Public/Types/ImportedAnimation.h"

#include <ozz/animation/offline/raw_animation.h>

std::size_t BakeAnimationPreviewTrack(const ImportedAnimationChannel& channel, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track);
