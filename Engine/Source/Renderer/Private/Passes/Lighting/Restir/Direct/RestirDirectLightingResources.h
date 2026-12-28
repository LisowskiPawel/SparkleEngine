// The targets direct lighting is written to, one per surface lobe.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

struct DirectLightingTextures final
{
	FrameGraphTextureHandle Diffuse = {};
	FrameGraphTextureHandle Specular = {};
	FrameGraphTextureHandle Subsurface = {};
};

DirectLightingTextures CreateDirectLightingTextures(FrameGraph& graph, RenderViewportExtent sceneExtent);
