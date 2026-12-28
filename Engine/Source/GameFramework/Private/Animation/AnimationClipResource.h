// One animation clip ready for playback, bound to the skeleton it animates.

#pragma once

#include "Animation/SkeletonResource.h"

#include <ozz/animation/runtime/animation.h>

#include <cstdint>
#include <span>

struct AnimationClipResource final
{
	std::size_t SkeletonIndex = 0;
	std::uint64_t SourceInstanceId = 0;
	float DurationSeconds = 0.0f;
	ozz::animation::Animation Animation;
};

// The clip binds to the skeleton it targets, which must be among those given.
AnimationClipResource LoadAnimationClip(std::span<const std::uint8_t> bytes, std::span<const SkeletonResource> skeletons);
