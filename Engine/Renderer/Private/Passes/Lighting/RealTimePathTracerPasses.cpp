#include "Passes/Lighting/RealTimePathTracerPasses.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferPasses.h"
#include "Passes/Lighting/Direct/RestirDirectLightingPasses.h"
#include "Passes/Lighting/LightingComposite.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"
#include "Passes/Lighting/Sky/Sky.h"

#include <array>

void AddRealTimePathTracerPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	RenderRayTracingScene& rayTracingScene,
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
