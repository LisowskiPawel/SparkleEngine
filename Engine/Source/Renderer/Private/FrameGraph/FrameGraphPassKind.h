#pragma once

#include <cstdint>

enum class FrameGraphPassKind : std::uint8_t
{
	None,
	Raster,
	Compute,
	RayTracing,
	Transfer,
	ExternalProvider,
};

constexpr const char* FrameGraphPassKindToString(FrameGraphPassKind kind) noexcept
{
	switch (kind)
	{
		case FrameGraphPassKind::Raster:
			return "Raster";
		case FrameGraphPassKind::Compute:
			return "Compute";
		case FrameGraphPassKind::RayTracing:
			return "RayTracing";
		case FrameGraphPassKind::Transfer:
			return "Transfer";
		case FrameGraphPassKind::ExternalProvider:
			return "ExternalProvider";
		default:
			return "None";
	}
}
