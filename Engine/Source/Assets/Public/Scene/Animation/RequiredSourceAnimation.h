// Identifies the one source animation a cooked scene must contain.

#pragma once

#include <cstdint>
#include <string>

struct RequiredSourceAnimation final
{
	std::uint32_t sourceIndex;
	std::string name;
	std::size_t channelCount;
};
