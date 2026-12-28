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
	const FrameGraphTextureHandle opaqueSceneColor = graph.CreateTexture({.Name = "OpaqueSceneColor", .Extent = extent, .Format = PixelFormat::R32G32B32A32_Float});

	graph.AddPass(
		"CopyOpaqueSceneColor",
		FrameGraphPassKind::Transfer,
		{{sceneColor, ResourceUsage::CopySource}, {opaqueSceneColor, ResourceUsage::CopyDest}},
		[opaqueSceneColor, sceneColor](PassCommandContext& context) { context.Resources.CopyTexture(context.CommandList, opaqueSceneColor, sceneColor); });
	return opaqueSceneColor;
}

FrameGraphTextureHandle AddTransparencyPass(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor)
{
	const bool bBlendedBatchesEmpty = frame.View.MeshBatches.BlendedBatches.empty();
	if (bBlendedBatchesEmpty)
	{
		return {};
	}

	const FrameGraphTextureHandle opaqueSceneColor = AddOpaqueSceneColorCopyPass(graph, frame.View.RenderExtent, sceneColor);
	const bool bIsRayTracing = GetGBufferAlgorithm() == GBufferAlgorithm::RayTracing;
	if (bIsRayTracing)
	{
		AddRayTracedTransparencyPass(graph, frame, gbuffer, sceneColor);
		return opaqueSceneColor;
	}

	AddRasterizedTransparencyPass(graph, frame, gpuMeshCache, gbuffer, sceneColor);
	return opaqueSceneColor;
}
