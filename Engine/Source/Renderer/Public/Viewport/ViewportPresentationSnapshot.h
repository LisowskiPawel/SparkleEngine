// The renderer's answer to a frontend: the viewport image that is ready to be shown.

#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Renderer/Public/UI/UiTextureHandle.h"

struct SPARKLE_RENDERER_API ViewportPresentationSnapshot final
{
	std::uint64_t Generation = 0;
	RenderViewportExtent Extent = {};
	UiTextureHandle Texture;
};
