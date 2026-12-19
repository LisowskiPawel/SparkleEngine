#pragma once

#include <cstdint>
#include <limits>

namespace ECS
{
	struct SkinningState final
	{
		std::uint32_t PoseSlot = (std::numeric_limits<std::uint32_t>::max)();
	};
}
