// One animation clip ready for playback, bound to the skeleton it animates.

#pragma once

#include "Animation/SkeletonResource.h"

#include <ozz/animation/runtime/animation.h>

#include <cstdint>
#include <span>

struct AnimationClipResource final
{
	std::size_t skeletonIndex = 0;
	std::uint64_t sourceInstanceId = 0;
	float durationSeconds = 0.0f;
	ozz::animation::Animation animation;
};

// The clip binds to the skeleton it targets, which must be among those given.
AnimationClipResource LoadAnimationClip(std::span<const std::uint8_t> bytes, std::span<const SkeletonResource> skeletons);
