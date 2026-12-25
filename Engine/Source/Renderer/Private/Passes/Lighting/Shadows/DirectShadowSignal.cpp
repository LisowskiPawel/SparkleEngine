#include "Passes/Lighting/Shadows/DirectShadowSignal.h"

#include "Passes/RenderFrame.h"
#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Shadows/DirectShadowSignalShader.h"
#include "Passes/Lighting/Shadows/DirectShadowSignalResources.h"
#include "Passes/Lighting/Shadows/DirectShadowControls.h"
#include "Passes/Lighting/Shadows/RayTracedShadowPassData.h"
#include "Passes/RayTracing/RayTracingMaterialPass.h"
#include "Passes/SceneShaderParameters.h"

#include <array>

template <typename TShader> static auto& BuildDirectShadowSignalParameters(FrameGraph& graph, const RenderFrame& frame, const RenderFrameGraphResources& resources)
{
	auto& parameters = graph.AllocParameters<TShader>();
	parameters->ShadowVisibilitySignal = resources.Transient.ShadowVisibilitySignal;
	parameters->CurrentReservoirSample = resources.History.DirectLightReservoir.Sample.Current;
	parameters->CurrentReservoirWeight = resources.History.DirectLightReservoir.Weight.Current;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	parameters->GBufferWorldNormal = resources.Transient.GBuffer.WorldNormal;

	BindSceneShaderParameters(frame, parameters, resources);
	BindRayTracedShadowParameters(frame.PreparedScene, parameters);

	return parameters;
}

void AddDirectShadowSignalPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderRayTracingScene& rayTracingScene, RenderFrameGraphResources& resources)
{
	CreateDirectShadowSignalResources(graph, sceneExtent, resources);
	if (!IsDirectShadowsActive())
	{
		graph.ClearColorAttachments("DirectShadowSignalClear", sceneExtent, std::array{resources.Transient.ShadowVisibilitySignal});
		return;
	}

	AddRayTracingMaterialPass<DirectShadowSignalCS, DirectShadowSignalRGS>(
		graph,
		rayTracingScene,
		sceneExtent,
		[&]<typename TShader>() -> auto& { return BuildDirectShadowSignalParameters<TShader>(graph, frame, resources); });
}
