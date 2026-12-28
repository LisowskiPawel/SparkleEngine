// The scene's GPU resources as one frame's graph sees them: its buffers, its sky textures and its acceleration structure.

#include "Passes/SceneGraphResources.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/RenderFrame.h"
#include "Textures/GpuTexture.h"

static FrameGraphTextureHandle RegisterSkyTexture(FrameGraph& graph, const GpuTexture& texture, const char* name)
{
	const FrameGraphTextureDesc desc = {.Name = name, .Extent = {texture.Width, texture.Height}, .Format = texture.Format};
	auto registerSkyTexture = graph.RegisterExternalTexture(desc, texture.Resource, texture.ShaderResourceView, RhiResourceState::ShaderResource);
	return registerSkyTexture;
}

SceneGraphResources RegisterSceneResources(FrameGraph& graph, const RenderFrame& frame)
{
	const RenderSky& sky = frame.Scene.Sky;
	const FrameGraphTextureHandle skyTexture = RegisterSkyTexture(graph, *sky.Image.Texture, "Sky");
	const bool bSameTexture = sky.SecondImage.Texture == sky.Image.Texture;
	SceneGraphResources registerSceneResources = {
		.Buffers = ImportGpuSceneBuffers(graph, frame.Scene.GpuBuffers),
		.Sky = skyTexture,
		.SecondSky = bSameTexture ? skyTexture : RegisterSkyTexture(graph, *sky.SecondImage.Texture, "SecondSky"),
		.Tlas = graph.RegisterExternalAccelerationStructure("SceneTlas", frame.SceneTlas)};
	return registerSceneResources;
}
