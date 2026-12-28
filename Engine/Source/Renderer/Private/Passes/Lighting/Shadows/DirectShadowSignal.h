// Traces the share of each pixel's selected direct light that reaches it.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class RayTracingScene;
struct GBufferTextures;
struct RenderFrame;
struct RestirReservoirTextures;

FrameGraphTextureHandle AddDirectShadowSignalPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RayTracingScene& rayTracingScene,
	const RestirReservoirTextures& lightReservoir,
	const GBufferTextures& gbuffer);
