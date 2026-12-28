// Blends the transparent surfaces of the scene over the lit image.

#include "Passes/Transparency/TransparencyPass.h"

#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferSettings.h"
#include "Passes/RenderFrame.h"
#include "Passes/Transparency/RasterizedTransparency.h"
#include "Passes/Transparency/RayTracedTransparency.h"

static FrameGraphTextureHandle AddOpaqueSceneColorCopyPass(FrameGraph& graph, RenderViewportExtent extent, FrameGraphTextureHandle sceneColor)
{
	const FrameGraphTextureHandle opaqueSceneColor = graph.CreateTexture({.name = "OpaqueSceneColor", .extent = extent, .format = PixelFormat::R32G32B32A32_Float});

	graph.AddPass(
		"CopyOpaqueSceneColor",
		FrameGraphPassKind::Transfer,
		{{sceneColor, ResourceUsage::CopySource}, {opaqueSceneColor, ResourceUsage::CopyDest}},
		[opaqueSceneColor, sceneColor](PassCommandContext& context) { context.Resources.CopyTexture(context.CommandList, opaqueSceneColor, sceneColor); });
	return opaqueSceneColor;
}

FrameGraphTextureHandle AddTransparencyPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	const SceneGraphResources& scene,
	const EmissiveTriangleLightHandles& emissiveTriangles,
	const GBufferTextures& gbuffer,
	FrameGraphTextureHandle sceneColor)
{
	if (frame.View.meshBatches.BlendedBatches.empty())
	{
		return {};
	}

	const FrameGraphTextureHandle opaqueSceneColor = AddOpaqueSceneColorCopyPass(graph, frame.View.renderExtent, sceneColor);
	if (CVarGBufferAlgorithm.Get() == GBufferAlgorithm::RayTracing)
	{
		AddRayTracedTransparencyPass(graph, frame, scene, emissiveTriangles, gbuffer, sceneColor);
		return opaqueSceneColor;
	}
	AddRasterizedTransparencyPass(graph, frame, gpuMeshCache, scene, emissiveTriangles, gbuffer, sceneColor);
	return opaqueSceneColor;
}
