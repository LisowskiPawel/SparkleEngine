// Brings the scene's acceleration structure up to date before any pass traces rays against it.

#include "Passes/RayTracing/RayTracingScenePass.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/RayTracing/RayTracingScene.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingScenePassLogger, "Renderer.RayTracingSceneFrameGraph");

static FrameGraphAccelerationStructureHandle RegisterSceneTlas(FrameGraph& graph, const RenderSceneFrame& scene)
{
	const auto tlas = graph.RegisterExternalAccelerationStructure("SceneTlas", scene.Tlas);
	return tlas;
}

void BindRayTracingScene(FrameGraph& graph, RayTracingSceneParameters& parameters, const RenderSceneFrame& scene)
{
	const auto& buffers = scene.GpuBuffers;
	const auto& hits = buffers.RayTracing;
	parameters.SceneTlas = RegisterSceneTlas(graph, scene);
	parameters.RayTracingHitVertices = graph.RegisterExternalBuffer(hits.Vertices, "RayTracingHitVertices");
	parameters.RayTracingHitIndices = graph.RegisterExternalBuffer(hits.Indices, "RayTracingHitIndices");
	parameters.RayTracingHitInstances = graph.RegisterExternalBuffer(hits.Instances, "RayTracingHitInstances");
	parameters.SkinInfluences = graph.RegisterExternalBuffer(hits.SkinInfluences, "RayTracingHitSkinInfluences");
	parameters.MeshInstances = graph.RegisterExternalBuffer(buffers.Geometry.MeshInstances, "MeshInstances");
	parameters.JointMatrices = graph.RegisterExternalBuffer(buffers.Geometry.JointMatrices, "JointMatrices");
	const auto& materials = *scene.Geometry.MaterialTable;
	parameters.SceneMaterials = graph.RegisterExternalBuffer(materials.GetMaterialBufferView(), "SceneMaterials");
	parameters.MaterialTextureTable = materials.GetTextureTable();
}

void AddRayTracingScenePass(FrameGraph& graph, const RenderSceneFrame& scene, RayTracingScene& rayTracingScene)
{
	const bool bIsNone = rayTracingScene.GetTraceMode() == RayTracingTraceMode::None;
	if (bIsNone)
	{
		throw Diagnostics::Error("The active device supports neither ray-tracing pipelines nor inline ray queries.");
	}

	const bool bMissingMaterials = !scene.Geometry.MeshInstances.empty() && scene.Geometry.MaterialTable->GetMaterials().empty();
	if (bMissingMaterials)
	{
		Diagnostics::Fatal(g_rayTracingScenePassLogger, __FILE__, __LINE__, "Traceable scene instances have no matching material records.");
	}

	const auto sceneTlas = RegisterSceneTlas(graph, scene);
	graph.AddPass(
		"RayTracingSceneBuild",
		FrameGraphPassKind::AccelerationStructureBuild,
		{{sceneTlas, ResourceUsage::AccelerationStructureBuild}},
		[&rayTracingScene, &geometry = scene.Geometry](PassCommandContext& context) { rayTracingScene.Build(context.CommandList, geometry, context.Diagnostics); });
}
