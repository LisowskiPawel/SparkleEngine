#include "Passes/Lighting/RealTimePathTracerPasses.h"

#include "Passes/RenderFrameGraphResources.h"
#include "Passes/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferPasses.h"
#include "Passes/Lighting/Restir/Direct/RestirDirectLightingPasses.h"
#include "Passes/Lighting/LightingComposite.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"
#include "Passes/Lighting/Sky/Sky.h"

#include <array>

void AddRealTimePathTracerPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	RayTracingScene& rayTracingScene,
	GpuMeshCache& gpuMeshCache,
	RenderFrameGraphResources& resources)
{
	const RenderViewportExtent extent = settings.RenderExtent;
	AddGBufferPasses(graph, frame, extent, gpuMeshCache, rayTracingScene, resources);

	AddRestirDirectLightingPasses(graph, frame, extent, rayTracingScene, resources);
	AddRestirIndirectLightingPasses(graph, frame, extent, resources);
	graph.ClearColorAttachments("SceneColor.Clear", extent, std::array{resources.Transient.Scene.SceneColor});
	AddLightingCompositePass(graph, extent, resources);
	AddSkyPass(graph, frame, extent, resources);
}
