// Shows one lighting term as the scene color, for the direct and indirect lighting view modes.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct DirectLightingTextures;
struct IndirectLightingTextures;
struct RenderFrame;

void AddLightingVisualizationPass(FrameGraph& graph, const RenderFrame& frame, const DirectLightingTextures& direct, const IndirectLightingTextures& indirect, FrameGraphTextureHandle sceneColor);
