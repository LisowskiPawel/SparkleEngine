#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"

class FrameGraphBuilder;
struct RenderFrame;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

void AddPresentationPasses(
    FrameGraphBuilder& builder,
    const RenderFrame& frame,
    const RenderFrameGraphSettings& settings,
    FrameGraphTextureHandle resolvedSceneColor,
    RenderFrameGraphResources& resources);
