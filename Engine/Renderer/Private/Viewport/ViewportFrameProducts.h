#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <cstdint>

struct ViewportFrameProducts final
{
	std::uint64_t Generation = 0;
	RenderViewportExtent OutputExtent;
	FrameGraphTextureHandle FinalColorLdr;
};
