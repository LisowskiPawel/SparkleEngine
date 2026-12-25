#include "Passes/GBuffer/GBufferPasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Passes/GBuffer/GBufferSettings.h"
#include "Passes/GBuffer/GBufferRenderTargets.h"
#include "Passes/GBuffer/SceneDepth.h"
#include "Passes/GBuffer/Raster/RasterizedGBufferMesh.h"
#include "Passes/GBuffer/RayTracing/RayTracingGBufferMesh.h"
#include "Passes/GBuffer/SkyMotionVector.h"

void AddGBufferPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
	GpuMeshCache& gpuMeshCache,
	RayTracingScene& rayTracingScene,
	RenderFrameGraphResources& resources)
{
	const GBufferAlgorithm algorithm = CVarGBufferAlgorithm.Get();

	CreateGBufferRenderTargets(graph, sceneExtent, algorithm, resources);

	switch (algorithm)
	{
		case GBufferAlgorithm::Rasterized:
			AddRasterizedGBufferMeshPass(graph, frame, gpuMeshCache, resources);
			break;
		case GBufferAlgorithm::RayTracing:
			AddRayTracingGBufferMeshPass(graph, frame, sceneExtent, rayTracingScene, resources);
			break;
		default:
			throw Diagnostics::Error("GBuffer graph construction received an invalid algorithm.");
	}

	AddSkyMotionVectorPass(graph, frame, sceneExtent, resources);
	AddSceneDepthPass(graph, frame, sceneExtent, resources);
}
