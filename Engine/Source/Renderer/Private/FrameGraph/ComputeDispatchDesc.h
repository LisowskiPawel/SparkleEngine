#pragma once

#include <cstdint>

struct RenderViewportExtent;

struct ComputeDispatchDesc
{
	std::uint32_t GroupCountX = 1;
	std::uint32_t GroupCountY = 1;
	std::uint32_t GroupCountZ = 1;

	static ComputeDispatchDesc Cover2D(RenderViewportExtent extent, std::uint32_t threadsX, std::uint32_t threadsY) noexcept;
};

struct RayTracingDispatchDimensions final
{
	std::uint32_t Width = 1;
	std::uint32_t Height = 1;
	std::uint32_t Depth = 1;
};
