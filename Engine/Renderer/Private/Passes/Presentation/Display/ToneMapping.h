#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;

FrameGraphTextureHandle AddToneMappingPass(
	FrameGraph& graph,
	RenderViewportExtent outputExtent,
	EngineToneMapper toneMapper,
	FrameGraphTextureHandle sceneColor,
	FrameGraphTextureHandle exposure);
