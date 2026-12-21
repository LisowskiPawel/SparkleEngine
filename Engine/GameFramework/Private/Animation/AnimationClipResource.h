#pragma once

#include <ozz/animation/runtime/animation.h>

#include <cstddef>
#include <cstdint>

struct AnimationClipResource final
{
	std::size_t skeletonIndex = 0;
	std::uint64_t sourceInstanceId = 0;
	float durationSeconds = 0.0f;
	ozz::animation::Animation animation;
};
