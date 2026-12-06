#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraphBuilder;
class RendererImageProviderStack;
struct RenderFrame;
struct RenderFrameGraphResources;

FrameGraphTextureHandle AddRestirRayReconstructionPass(
    FrameGraphBuilder& builder,
    const RenderFrame& frame,
    RenderViewportExtent sceneExtent,
    RendererImageProviderStack& imageProviders,
    const RenderFrameGraphResources& resources);
