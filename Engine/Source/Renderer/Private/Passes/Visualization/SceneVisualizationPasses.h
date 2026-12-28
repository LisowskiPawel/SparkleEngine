// Replaces the scene color with the debug view the view mode asks for.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct DirectLightingTextures;
struct GBufferTextures;
struct IndirectLightingTextures;
struct RenderFrame;

void AddSceneVisualizationPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GBufferTextures& gbuffer,
	const DirectLightingTextures& direct,
	const IndirectLightingTextures& indirect,
	FrameGraphTextureHandle sceneColor);
