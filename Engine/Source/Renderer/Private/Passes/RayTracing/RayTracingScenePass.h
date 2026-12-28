// Brings the scene's acceleration structure up to date before any pass traces rays against it.

#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
class RayTracingScene;
struct RenderFrame;

void AddRayTracingScenePass(FrameGraph& graph, const RenderFrame& frame, RayTracingScene& rayTracingScene, FrameGraphAccelerationStructureHandle sceneTlas);
