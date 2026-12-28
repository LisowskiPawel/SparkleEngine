// The GBuffer stage: fills the surface description of what the camera sees, with the configured algorithm.

#include "Passes/GBuffer/GBufferPasses.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Passes/FrameHistory.h"
#include "Passes/GBuffer/GBufferSettings.h"
#include "Passes/GBuffer/Raster/RasterizedGBufferMesh.h"
#include "Passes/GBuffer/RayTracing/RayTracingGBufferMesh.h"
#include "Passes/GBuffer/SceneDepth.h"
#include "Passes/GBuffer/SkyMotionVector.h"
#include "Passes/RenderFrame.h"

GBufferTextures AddGBufferPasses(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const RayTracingScene& rayTracingScene, const SceneGraphResources& scene)
{
	const GBufferTextures gbuffer = CreateGBufferTextures(graph, frame.View.renderExtent, frame.History->GBuffer);

	switch (CVarGBufferAlgorithm.Get())
	{
		case GBufferAlgorithm::Rasterized:
			AddRasterizedGBufferMeshPass(graph, frame, gpuMeshCache, scene, gbuffer);
			break;
		case GBufferAlgorithm::RayTracing:
			AddRayTracingGBufferMeshPass(graph, frame, rayTracingScene, scene, gbuffer);
			break;
		default:
			throw Diagnostics::Error("GBuffer graph construction received an invalid algorithm.");
	}

	AddSkyMotionVectorPass(graph, frame, gbuffer);
	AddSceneDepthPass(graph, frame, gbuffer);
	QueueGBufferExtraction(graph, gbuffer, frame.History->GBuffer);
	return gbuffer;
}
