#include "Passes/Lighting/RealTimePathTracerPasses.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/Graph/RenderFrameGraphSettings.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/GBuffer/GBufferPasses.h"
#include "Passes/Lighting/Direct/RestirDirectLightingPasses.h"
#include "Passes/Lighting/LightingComposite.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"
#include "Passes/Lighting/Sky/Sky.h"

#include <array>

void AddRealTimePathTracerPasses(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	RenderRayTracingScene& rayTracingScene,
	GpuMeshCache& gpuMeshCache,
	RenderFrameGraphResources& resources)
{
	const RenderViewportExtent extent = settings.RenderExtent;
	AddGBufferPasses(builder, frame, extent, gpuMeshCache, rayTracingScene, resources);

	AddRestirDirectLightingPasses(builder, frame, extent, rayTracingScene, resources);
	AddRestirIndirectLightingPasses(builder, frame, extent, resources);
	builder.ClearColorAttachments("SceneColor.Clear", extent, std::array{resources.Transient.Scene.SceneColor});
	AddLightingCompositePass(builder, extent, resources);
	AddSkyPass(builder, frame, extent, resources);
}
