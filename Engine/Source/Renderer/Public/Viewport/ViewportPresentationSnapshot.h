// The renderer's answer to a frontend: the viewport image that is ready to be shown.

#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"

struct ViewportPresentationSnapshot final
{
	std::uint64_t Generation = 0;
	// Empty until a frame has rendered the viewport.
	RenderViewportExtent Extent = {};
};
