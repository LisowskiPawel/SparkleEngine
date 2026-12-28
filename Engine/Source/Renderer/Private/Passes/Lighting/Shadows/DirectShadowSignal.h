// Traces the share of each pixel's selected direct light that reaches it.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class RayTracingScene;
struct EmissiveTriangleLightHandles;
struct GBufferTextures;
struct RenderFrame;
struct RestirReservoirTextures;
struct SceneGraphResources;

FrameGraphTextureHandle AddDirectShadowSignalPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RayTracingScene& rayTracingScene,
	const RestirReservoirTextures& lightReservoir,
	const SceneGraphResources& scene,
	const EmissiveTriangleLightHandles& emissiveTriangles,
	const GBufferTextures& gbuffer);
