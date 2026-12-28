// The kinds of work a pass can do, which decide the thread that records it and how it is labelled.

#pragma once

#include <cstdint>

enum class FrameGraphPassKind : std::uint8_t
{
	Raster,
	Compute,
	RayTracing,
	AccelerationStructureBuild,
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
		case FrameGraphPassKind::AccelerationStructureBuild:
			return "AccelerationStructureBuild";
		case FrameGraphPassKind::Transfer:
			return "Transfer";
		case FrameGraphPassKind::ExternalProvider:
			return "ExternalProvider";
	}

	return "Unknown";
}
