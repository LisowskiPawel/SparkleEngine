#include "../../PCH.h"
#include "Passes/Scene/RayTracingScenePass.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "Scene/RayTracing/RenderRayTracingScene.h"

static constexpr std::string_view RayTracingSceneBuildPassName = "RayTracingSceneBuild";

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingSceneFrameGraphLogger, "Renderer.RayTracingSceneFrameGraph");

void AddRayTracingScenePass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderRayTracingScene& rayTracingScene, RenderFrameGraphResources& resources)
{
	const bool bMissingMaterials = !frame.PreparedScene.primitives.empty() && frame.PreparedScene.materials.empty();
	if (bMissingMaterials)
	{
		Diagnostics::Fatal(g_rayTracingSceneFrameGraphLogger, __FILE__, __LINE__, "Traceable scene instances have no matching material records.");
	}

	const auto sceneTlas = builder.ImportAccelerationStructure("SceneTlas", frame.SceneTlas);
	resources.SceneTlas = sceneTlas;

	builder.AddPass(
	    RayTracingSceneBuildPassName,
	    EFrameGraphPassKind::Compute,
	    [sceneTlas](PassResourceBuilder& resourceBuilder) { resourceBuilder.DeclareUsage(sceneTlas.GetResourceHandle(), ResourceUsage::AccelerationStructureBuild, "SceneTlas"); },
	    [&rayTracingScene, &frame](PassCommandContext& context) { rayTracingScene.Build(context.Commands.GetRenderCommandList(), frame.PreparedScene, &context.Diagnostics); });
}
