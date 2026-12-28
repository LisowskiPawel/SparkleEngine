// Draws the sky where the camera sees no geometry.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct RenderFrame;
struct SceneGraphResources;

void AddSkyPass(FrameGraph& graph, const RenderFrame& frame, const SceneGraphResources& scene, FrameGraphTextureHandle sceneDepth, FrameGraphTextureHandle sceneColor);
