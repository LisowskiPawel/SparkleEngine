// The upscaling stage: picks an upscaler the device supports and brings the lit scene to the output resolution with it.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Passes/PostProcessing/Upscaling/UpscalerKind.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct GBufferTextures;
struct LitSceneColor;
struct RenderFrame;

RenderViewportExtent ResolveRenderExtent(RenderViewMode viewMode, RenderViewportExtent outputExtent);
float GetUpscalerMipBias(RenderViewMode viewMode, float renderFraction);

// Whether the upscaler turns the sub-pixel offsets of successive frames into detail. Without that they only shake the image.
bool UpscalerIntegratesJitter(RenderViewMode viewMode);
FrameGraphTextureHandle AddUpscalingPasses(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, const GBufferTextures& gbuffer, FrameGraphTextureHandle exposure);

// Frees what the upscaler keeps between frames. The GPU must be done with it.
void ReleaseUpscaler(UpscalerKind upscaler) noexcept;
