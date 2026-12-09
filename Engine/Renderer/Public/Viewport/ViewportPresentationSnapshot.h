#pragma once

#include "ViewportContracts.h"
#include "Renderer/Public/UI/UiTextureHandle.h"

struct SPARKLE_RENDERER_API ViewportPresentationSnapshot final
{
	std::uint64_t Generation = 0;
	RenderViewportExtent Extent = {};
	UiTextureHandle Texture;
};
