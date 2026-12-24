#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class RendererImageProviderStack;
struct RenderFrame;
struct RenderFrameGraphResources;

FrameGraphTextureHandle AddRestirRayReconstructionPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
	RendererImageProviderStack& imageProviders,
	const RenderFrameGraphResources& resources);
