#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct RenderFrame;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

FrameGraphTextureHandle AddPresentationPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	FrameGraphTextureHandle resolvedSceneColor,
	const RenderFrameGraphResources& resources);
