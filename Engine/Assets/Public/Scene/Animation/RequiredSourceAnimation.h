#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

struct RequiredSourceAnimation final
{
	std::uint32_t sourceIndex;
	std::string name;
	std::size_t channelCount;
};
