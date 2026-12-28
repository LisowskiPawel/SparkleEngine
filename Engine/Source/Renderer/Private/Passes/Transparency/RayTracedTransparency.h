// Traces the camera rays through the transparent surfaces in front of the opaque scene.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct EmissiveTriangleLightHandles;
struct GBufferTextures;
struct RenderFrame;
struct SceneGraphResources;

void AddRayTracedTransparencyPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const SceneGraphResources& scene,
	const EmissiveTriangleLightHandles& emissiveTriangles,
	const GBufferTextures& gbuffer,
	FrameGraphTextureHandle sceneColor);
