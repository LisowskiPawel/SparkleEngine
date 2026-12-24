#pragma once

class FrameGraphBuilder;
struct RenderFrameGraphImportedSceneResources;
struct PreparedRenderScene;

RenderFrameGraphImportedSceneResources ImportRenderSceneResources(FrameGraphBuilder& builder, const PreparedRenderScene& scene);
