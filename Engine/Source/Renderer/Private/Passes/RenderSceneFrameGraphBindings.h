#pragma once

class FrameGraph;
struct RenderFrameGraphImportedSceneResources;
struct PreparedRenderScene;

RenderFrameGraphImportedSceneResources ImportRenderSceneResources(FrameGraph& graph, const PreparedRenderScene& scene);
