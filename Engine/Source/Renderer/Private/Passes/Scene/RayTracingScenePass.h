#pragma once

struct RenderFrame;

class FrameGraph;
class RenderRayTracingScene;
struct RenderFrameGraphResources;

void AddRayTracingScenePass(FrameGraph& graph, const RenderFrame& frame, RenderRayTracingScene& rayTracingScene, RenderFrameGraphResources& resources);
