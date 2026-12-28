// Upscales and anti-aliases the lit scene with NVIDIA DLSS Super Resolution.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraph;
struct GBufferTextures;
struct LitSceneColor;
struct RenderFrame;

bool IsDlssSupported() noexcept;
RenderViewportExtent ResolveDlssRenderExtent(UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent);
FrameGraphTextureHandle AddDlssUpscalingPass(FrameGraph& graph, const RenderFrame& frame, const LitSceneColor& sceneColor, const GBufferTextures& gbuffer, FrameGraphTextureHandle exposure);
void ReleaseDlss() noexcept;
