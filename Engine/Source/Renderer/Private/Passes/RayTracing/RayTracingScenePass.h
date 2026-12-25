#pragma once

struct RenderFrame;

class FrameGraph;
class RayTracingScene;
struct RenderFrameGraphResources;

void AddRayTracingScenePass(FrameGraph& graph, const RenderFrame& frame, RayTracingScene& rayTracingScene, RenderFrameGraphResources& resources);
