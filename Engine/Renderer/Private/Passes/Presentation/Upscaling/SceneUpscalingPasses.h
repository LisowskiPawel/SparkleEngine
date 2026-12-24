#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Passes/Presentation/PresentationPolicy.h"

class FrameGraph;
class RendererImageProviderStack;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

FrameGraphTextureHandle AddSceneUpscalingPass(
	FrameGraph& graph,
	const RenderFrameGraphSettings& settings,
	SceneUpscalingMethod method,
	FrameGraphTextureHandle inputColor,
	RendererImageProviderStack& imageProviders,
	const RenderFrameGraphResources& resources);
