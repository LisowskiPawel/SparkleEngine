// The lit scene as the lighting stage hands it on: its image, the resolution it has and whether it is still jittered.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <DirectXMath.h>

#include <optional>

struct LitSceneColor final
{
	FrameGraphTextureHandle Texture;
	RenderViewportExtent Extent;
	// The sub-pixel offset the image was sampled with; empty once a denoiser has integrated it into anti-aliasing.
	std::optional<DirectX::XMFLOAT2> JitterNdc;

	// Some denoisers anti-alias and upscale in the same step, which leaves the upscaler nothing to do.
	bool IsResolved(RenderViewportExtent outputExtent) const noexcept { return !JitterNdc && Extent == outputExtent; }
};
