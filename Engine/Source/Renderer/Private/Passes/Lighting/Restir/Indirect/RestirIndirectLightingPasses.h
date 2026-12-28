// Indirect lighting: traces one path per pixel and shades with it, or with the path ReSTIR resampled across time and space.

#pragma once

#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingResources.h"

struct GBufferTextures;
struct RenderFrame;
struct RestirReservoirHistory;

IndirectLightingTextures AddRestirIndirectLightingPasses(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, RestirReservoirHistory& history);
