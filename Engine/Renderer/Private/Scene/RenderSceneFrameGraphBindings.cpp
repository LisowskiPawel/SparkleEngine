#include "Scene/RenderSceneFrameGraphBindings.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Interop/ResourceState.h"
#include "Scene/GpuScene/RenderSceneFrameGraphResources.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Textures/RendererTexture.h"

RenderFrameGraphImportedSceneResources ImportRenderSceneResources(FrameGraph& graph, const PreparedRenderScene& scene)
{
	const RendererTexture& skyTexture = *scene.sky.texture;
	const FrameGraphTextureDesc desc = FrameGraphTextureDesc::CreateColor("Sky", skyTexture.Width, skyTexture.Height, skyTexture.Format);
	return {.Sky = graph.ImportTexture(desc, skyTexture.Resource, skyTexture.ShaderResourceView, ResourceState::ShaderResource), .Scene = ImportRenderSceneGpuResources(graph, *scene.gpuBindings)};
}
