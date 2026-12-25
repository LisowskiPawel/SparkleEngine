#pragma once

#include "Core/Public/Diagnostics/Error.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/RayTracing/RayTracingTraceMode.h"
#include "Passes/RayTracing/RayTracingMaterialPipelineShaders.h"
#include "FrameGraph/Pipeline/RayTracingPipelineInitializer.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Scene/RayTracing/RayTracingScene.h"

#include <vector>

// Traces the same material hits through inline ray queries or a ray-tracing pipeline, as selected by the scene.
template <typename TInlineShader, typename TRayGenerationShader, typename TBuildParameters>
void AddRayTracingMaterialPass(FrameGraph& graph, const RayTracingScene& scene, RenderViewportExtent extent, TBuildParameters&& buildParameters)
{
	if (scene.GetExecutionFrontend() == RayTracingTraceMode::Inline)
	{
		graph.Dispatch<TInlineShader>(buildParameters.template operator()<TInlineShader>(), ComputeDispatchDesc::Cover2D(extent, 8u, 8u));
		return;
	}
	if (scene.GetExecutionFrontend() != RayTracingTraceMode::Pipeline)
	{
		throw Diagnostics::Error("Ray-tracing material pass has no supported execution frontend.");
	}

	// Record order matches RayTracingMaterialHitGroup, selected during TLAS preparation.
	static const RayTracingPipelineInitializer composition = RayTracingPipelineInitializer::Create<TRayGenerationShader>(
		std::vector{RayTracingPipelineInitializer::Shader<RayTracingMaterialMiss>()},
		std::vector{
			RayTracingHitGroupInitializer::Triangles<RayTracingMaterialClosestHit>("RayTracingMaterialOpaqueHitGroup"),
			RayTracingHitGroupInitializer::Triangles<RayTracingMaterialClosestHit, RayTracingMaterialAnyHit>("RayTracingMaterialAlphaTestedHitGroup")
		});
	graph.TraceRays<TRayGenerationShader>(composition, buildParameters.template operator()<TRayGenerationShader>(), {.Width = extent.Width, .Height = extent.Height});
}
