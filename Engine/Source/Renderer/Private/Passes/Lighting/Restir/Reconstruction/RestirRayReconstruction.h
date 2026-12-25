#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class RendererImageProviderStack;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

FrameGraphTextureHandle AddRestirRayReconstructionPass(
	FrameGraph& graph,
	const RenderFrameGraphSettings& settings,
	RendererImageProviderStack& imageProviders,
	const RenderFrameGraphResources& resources);
