// Brings the scene's acceleration structure up to date before any pass traces rays against it.

#include "Passes/RayTracing/RayTracingScenePass.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/RenderFrame.h"
#include "Scene/RayTracing/RayTracingScene.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingScenePassLogger, "Renderer.RayTracingSceneFrameGraph");

FrameGraphAccelerationStructureHandle RegisterSceneTlas(FrameGraph& graph, const RenderFrame& frame)
{
	const auto tlas = graph.RegisterExternalAccelerationStructure("SceneTlas", frame.SceneTlas);
	return tlas;
}

RayTracingHitBuffers RegisterRayTracingHitBuffers(FrameGraph& graph, const GpuSceneHitGeometryBufferViews& hits)
{
	const RayTracingHitBuffers buffers{
		.Vertices = graph.RegisterExternalBuffer(hits.Vertices, "RayTracingHitVertices"),
		.Indices = graph.RegisterExternalBuffer(hits.Indices, "RayTracingHitIndices"),
		.Instances = graph.RegisterExternalBuffer(hits.Instances, "RayTracingHitInstances"),
		.SkinInfluences = graph.RegisterExternalBuffer(hits.SkinInfluences, "RayTracingHitSkinInfluences")};
	return buffers;
}

void AddRayTracingScenePass(FrameGraph& graph, const RenderFrame& frame, RayTracingScene& rayTracingScene)
{
	const bool bIsNone = rayTracingScene.GetTraceMode() == RayTracingTraceMode::None;
	if (bIsNone)
	{
		throw Diagnostics::Error("The active device supports neither ray-tracing pipelines nor inline ray queries.");
	}

	const bool bMissingMaterials = !frame.Scene.MeshInstances.empty() && frame.Scene.MaterialTable->GetMaterials().empty();
	if (bMissingMaterials)
	{
		Diagnostics::Fatal(g_rayTracingScenePassLogger, __FILE__, __LINE__, "Traceable scene instances have no matching material records.");
	}

	const auto sceneTlas = RegisterSceneTlas(graph, frame);
	graph.AddPass(
		"RayTracingSceneBuild",
		FrameGraphPassKind::AccelerationStructureBuild,
		{{sceneTlas, ResourceUsage::AccelerationStructureBuild}},
		[&rayTracingScene, &frame](PassCommandContext& context) { rayTracingScene.Build(context.CommandList, frame.Scene, context.Diagnostics); });
}
