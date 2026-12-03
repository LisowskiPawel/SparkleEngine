#pragma once

#include <cstdint>
#include <limits>

namespace ECS
{
	struct AnimationResourceHandle final
	{
		std::uint32_t Slot = (std::numeric_limits<std::uint32_t>::max)();

		constexpr bool IsValid() const noexcept { return Slot != (std::numeric_limits<std::uint32_t>::max)(); }
	};

	struct PoseSlotHandle final
	{
		std::uint32_t Slot = (std::numeric_limits<std::uint32_t>::max)();
	};

	struct AnimationState final
	{
		AnimationResourceHandle Resource;
		float TimeSeconds = 0.0f;
		float PlaybackRate = 1.0f;
		bool bPlaying = true;
		bool bLooping = true;
	};

	struct SkinningState final
	{
		PoseSlotHandle Pose;
	};
}
