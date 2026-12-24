#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <string_view>

class FrameGraph;
struct RenderFrameGraphResources;

struct LightingReservoirTextures final
{
	FrameGraphTextureHandle Sample;
	FrameGraphTextureHandle Weight;
};

LightingReservoirTextures CreateLightingReservoirTextures(FrameGraph& graph, RenderViewportExtent extent, std::string_view name);

void CreateDirectLightingRenderTargets(FrameGraph& graph, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
void CreateIndirectLightingRenderTargets(FrameGraph& graph, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
