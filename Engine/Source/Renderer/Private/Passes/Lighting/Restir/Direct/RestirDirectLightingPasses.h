// Direct lighting by ReSTIR: picks one light per pixel by resampling across time and space, then shades with it.

#pragma once

#include "Passes/Lighting/Restir/Direct/RestirDirectLightingResources.h"

class RayTracingScene;
struct EmissiveTriangleLightHandles;
struct GBufferTextures;
struct RenderFrame;
struct SceneGraphResources;

DirectLightingTextures AddRestirDirectLightingPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RayTracingScene& rayTracingScene,
	const SceneGraphResources& scene,
	const EmissiveTriangleLightHandles& emissiveTriangles,
	const GBufferTextures& gbuffer);
