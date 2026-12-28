// Shows one lighting term as the scene color, for the direct and indirect lighting view modes.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct DirectLightingTextures;
struct IndirectLightingTextures;
struct RenderView;

void AddLightingVisualizationPass(FrameGraph& graph, const RenderView& view, const DirectLightingTextures& direct, const IndirectLightingTextures& indirect, FrameGraphTextureHandle sceneColor);
