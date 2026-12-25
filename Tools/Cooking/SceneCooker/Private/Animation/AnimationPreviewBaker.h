// Bakes one imported animation channel into an Ozz joint track sampled for preview playback.

#pragma once

#include "SourceImporters/Public/Types/ImportedAnimation.h"

#include <ozz/animation/offline/raw_animation.h>

std::size_t BakeAnimationPreviewTrack(const ImportedAnimationChannel& channel, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track);
