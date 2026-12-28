// Draws the sky where the camera sees no geometry.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct RenderFrame;
struct RenderSky;

void AddSkyPass(FrameGraph& graph, const RenderFrame& frame, FrameGraphTextureHandle sceneDepth, FrameGraphTextureHandle sceneColor);

void RegisterSkyTextures(FrameGraph& graph, const RenderSky& sky, FrameGraphTextureHandle& primary, FrameGraphTextureHandle& secondary);
