// The targets indirect lighting is written to, one per surface lobe.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

struct IndirectLightingTextures final
{
	FrameGraphTextureHandle Diffuse = {};

	// The alpha holds how far the reflected ray travelled, which tells a denoiser how the reflection moves. Zero without a reflection.
	FrameGraphTextureHandle Specular = {};
};

IndirectLightingTextures CreateIndirectLightingTextures(FrameGraph& graph, RenderViewportExtent sceneExtent);
