// The upscaling stage: picks an upscaler the device supports and brings the lit scene to the output resolution with it.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct GBufferTextures;
struct LitSceneColor;
struct RenderFrame;

const char* GetUpscalerName(UpscalerKind upscaler) noexcept;
// The upscaler the settings ask for, or Linear when the device cannot run it.
UpscalerKind SelectUpscaler() noexcept;
RenderViewportExtent ResolveRenderExtent(UpscalerKind upscaler, UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent);
// Whether the upscaler turns the sub-pixel offsets of successive frames into detail. Without that they only shake the image.
bool UpscalerIntegratesJitter(UpscalerKind upscaler) noexcept;
FrameGraphTextureHandle AddUpscalingPasses(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, const GBufferTextures& gbuffer, FrameGraphTextureHandle exposure);
// Frees what the upscaler keeps between frames. The GPU must be done with it.
void ReleaseUpscaler(UpscalerKind upscaler) noexcept;
