// Sizes a compute dispatch in thread groups.

#pragma once

#include <cstdint>

struct RenderViewportExtent;

struct ComputeDispatchDesc final
{
	std::uint32_t GroupCountX = 1;
	std::uint32_t GroupCountY = 1;
	std::uint32_t GroupCountZ = 1;

	static ComputeDispatchDesc Cover2D(RenderViewportExtent extent, std::uint32_t threadsX, std::uint32_t threadsY) noexcept;
};
