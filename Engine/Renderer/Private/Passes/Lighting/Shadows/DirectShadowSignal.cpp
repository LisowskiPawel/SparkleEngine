#include "Passes/Lighting/Shadows/DirectShadowSignal.h"

#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/Shadows/DirectShadowSignalShader.h"
#include "Passes/Lighting/Shadows/DirectShadowSignalResources.h"
#include "Passes/Lighting/Shadows/DirectShadowControls.h"
#include "Passes/Lighting/LightingTargetClear.h"
#include <array>
#include "RayTracing/Effects/Shadows/RayTracedShadowPassData.h"
#include "RayTracing/RayTracingMaterialPass.h"
#include "ShaderData/SceneShaderParameters.h"

template <typename TShader> static auto& BuildDirectShadowSignalParameters(FrameGraphBuilder& builder, const RenderFrame& frame, const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<TShader>();
	parameters->ShadowVisibilitySignal = resources.Transient.ShadowVisibilitySignal;
	parameters->CurrentReservoirSample = resources.History.DirectLightReservoir.Sample.Current;
	parameters->CurrentReservoirWeight = resources.History.DirectLightReservoir.Weight.Current;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	parameters->GBufferWorldNormal = resources.Transient.GBuffer.WorldNormal;

	BindSceneShaderParameters(frame, parameters, resources);
	BindRayTracedShadowParameters(frame.PreparedScene, parameters);

	return parameters;
}

void AddDirectShadowSignalPass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderRayTracingScene& rayTracingScene, RenderFrameGraphResources& resources)
{
	CreateDirectShadowSignalResources(builder, sceneExtent, resources);
	if (!IsDirectShadowsActive())
	{
		const std::array targets{resources.Transient.ShadowVisibilitySignal};
		AddLightingTargetClearPass(builder, "DirectShadowSignalClear", sceneExtent, targets);
		return;
	}

	AddRayTracingMaterialPass<DirectShadowSignalCS, DirectShadowSignalRGS>(
		builder,
		"DirectShadowSignal",
		rayTracingScene,
		ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u),
		RayTracingDispatchDimensions{.Width = sceneExtent.Width, .Height = sceneExtent.Height, .Depth = 1u},
		[&]<typename TShader>() -> auto& { return BuildDirectShadowSignalParameters<TShader>(builder, frame, resources); });
}
