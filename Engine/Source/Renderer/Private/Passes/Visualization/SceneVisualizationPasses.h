// Replaces the scene color with the debug view the view mode asks for.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct DirectLightingTextures;
struct GBufferTextures;
struct IndirectLightingTextures;
struct RenderView;

void AddSceneVisualizationPasses(
	FrameGraph& graph,
	const RenderView& view,
	const GBufferTextures& gbuffer,
	const DirectLightingTextures& direct,
	const IndirectLightingTextures& indirect,
	FrameGraphTextureHandle sceneColor);
