#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"
#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

class FrameGraphBuilder;

FrameGraphTextureHandle AddToneMappingPass(
    FrameGraphBuilder& builder,
    RenderViewportExtent outputExtent,
    EngineToneMapper toneMapper,
    FrameGraphTextureHandle sceneColor,
    FrameGraphTextureHandle exposure);
