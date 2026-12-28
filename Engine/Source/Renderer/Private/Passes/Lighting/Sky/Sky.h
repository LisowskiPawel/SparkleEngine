// Draws the sky where the camera sees no geometry.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct RenderSky;
struct RenderView;

void AddSkyPass(FrameGraph& graph, const RenderView& view, const RenderSky& sky, FrameGraphTextureHandle sceneDepth, FrameGraphTextureHandle sceneColor);

void RegisterSkyTextures(FrameGraph& graph, const RenderSky& sky, FrameGraphTextureHandle& primary, FrameGraphTextureHandle& secondary);
