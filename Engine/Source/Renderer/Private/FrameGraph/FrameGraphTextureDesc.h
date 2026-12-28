// Describes a texture a frame creates or registers.

#pragma once

#include "RHI/Public/Formats/PixelFormat.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <array>
#include <string>

struct FrameGraphTextureDesc final
{
	std::string Name;
	RenderViewportExtent Extent;
	PixelFormat Format = PixelFormat::Unknown;

	// What an attachment that loads with a clear is set to.
	std::array<float, 4> ClearColor = {0.0f, 0.0f, 0.0f, 1.0f};
	// The format is a depth format and the texture is only drawn to as a depth-stencil attachment.
	bool bDepthStencil = false;
};
