// What a rendered frame leaves behind for its viewport.

#pragma once

#include "FrameGraph/Resources/PooledResource.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cstdint>

struct ViewportFrameProducts final
{
	std::uint64_t Generation = 0;
	RenderViewportExtent OutputExtent;
	// Empty until a frame has rendered the viewport.
	PooledResourceRef FinalColorLdr;
};
