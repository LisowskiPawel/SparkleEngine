#pragma once

#include "Core/Public/Diagnostics/Error.h"
#include "FrameGraph/FrameGraph.h"
#include "Scene/RayTracing/RayTracingExecutionFrontend.h"
#include "Passes/RayTracing/RayTracingMaterialPipelineShaders.h"
#include "FrameGraph/Pipeline/RayTracingPipelineComposition.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Scene/RayTracing/RenderRayTracingScene.h"

#include <vector>

// Traces the same material hits through inline ray queries or a ray-tracing pipeline, as selected by the scene.
template <typename TInlineShader, typename TRayGenerationShader, typename TBuildParameters>
void AddRayTracingMaterialPass(FrameGraph& graph, const RenderRayTracingScene& scene, RenderViewportExtent extent, TBuildParameters&& buildParameters)
{
	if (scene.GetExecutionFrontend() == RayTracingExecutionFrontend::Inline)
	{
		graph.Dispatch<TInlineShader>(buildParameters.template operator()<TInlineShader>(), ComputeDispatchDesc::Cover2D(extent, 8u, 8u));
		return;
	}
	if (scene.GetExecutionFrontend() != RayTracingExecutionFrontend::Pipeline)
	{
		throw Diagnostics::Error("Ray-tracing material pass has no supported execution frontend.");
	}

	// Record order matches RayTracingMaterialHitGroup, selected during TLAS preparation.
	static const RayTracingPipelineComposition composition = RayTracingPipelineComposition::Create<TRayGenerationShader>(
		std::vector{RayTracingPipelineComposition::Shader<RayTracingMaterialMiss>()},
		std::vector{
			RayTracingHitGroupComposition::Triangles<RayTracingMaterialClosestHit>("RayTracingMaterialOpaqueHitGroup"),
			RayTracingHitGroupComposition::Triangles<RayTracingMaterialClosestHit, RayTracingMaterialAnyHit>("RayTracingMaterialAlphaTestedHitGroup")
		});
	graph.TraceRays<TRayGenerationShader>(composition, buildParameters.template operator()<TRayGenerationShader>(), {.Width = extent.Width, .Height = extent.Height});
}
