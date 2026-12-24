#pragma once

#include <cstdint>

enum class RhiMemoryResidencyClass : std::uint8_t
{
	DeviceLocal,
	HostUpload,
	HostReadback,
};
