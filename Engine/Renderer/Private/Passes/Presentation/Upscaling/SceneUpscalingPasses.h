#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Passes/Presentation/PresentationPolicy.h"

class FrameGraphBuilder;
class RendererImageProviderStack;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

FrameGraphTextureHandle AddSceneUpscalingPass(
    FrameGraphBuilder& builder,
    const RenderFrameGraphSettings& settings,
    SceneUpscalingMethod method,
    FrameGraphTextureHandle inputColor,
    RendererImageProviderStack& imageProviders,
    const RenderFrameGraphResources& resources);
