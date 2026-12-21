#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <string_view>

class FrameGraphBuilder;
struct RenderFrameGraphResources;

struct LightingReservoirTextures final
{
	FrameGraphTextureHandle Sample;
	FrameGraphTextureHandle Weight;
};

LightingReservoirTextures CreateLightingReservoirTextures(FrameGraphBuilder& builder, RenderViewportExtent extent, std::string_view name);

void CreateDirectLightingRenderTargets(FrameGraphBuilder& builder, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
void CreateIndirectLightingRenderTargets(FrameGraphBuilder& builder, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources);
