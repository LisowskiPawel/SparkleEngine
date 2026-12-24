#pragma once

#include <cstdint>

enum class EFrameGraphPassKind : std::uint8_t
{
	None,
	Raster,
	Compute,
	RayTracing,
	Transfer,
	ExternalProvider,
};

constexpr const char* FrameGraphPassKindToString(EFrameGraphPassKind kind) noexcept
{
	switch (kind)
	{
		case EFrameGraphPassKind::Raster:
			return "Raster";
		case EFrameGraphPassKind::Compute:
			return "Compute";
		case EFrameGraphPassKind::RayTracing:
			return "RayTracing";
		case EFrameGraphPassKind::Transfer:
			return "Transfer";
		case EFrameGraphPassKind::ExternalProvider:
			return "ExternalProvider";
		default:
			return "None";
	}
}
