#include "../../../PCH.h"
#include "Passes/Lighting/Direct/RestirDirectLightingPasses.h"

#include "Core/Public/Math/MathUtils.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Lighting/Direct/DirectLightingControls.h"
#include "Passes/Lighting/Direct/DirectLightingShaders.h"
#include "Passes/Lighting/LightingRenderTargets.h"
#include "Passes/Lighting/LightingTargetClear.h"
#include "Passes/Lighting/Shadows/DirectShadowControls.h"
#include "Passes/Lighting/Shadows/DirectShadowSignal.h"
#include "ShaderData/SceneShaderParameters.h"

struct DirectLightTemporalReservoir final
{
	FrameGraphTextureHandle Sample;
	FrameGraphTextureHandle Weight;
};

static DirectLightTemporalReservoir CreateDirectLightTemporalReservoir(FrameGraphBuilder& builder, RenderViewportExtent extent)
{
	const auto create = [&](const char* name)
	{
		const auto desc = FrameGraphTextureDesc::CreateColor(name, extent.Width, extent.Height, PixelFormat::R32G32B32A32_Float);
		return builder.CreateTexture(desc);
	};
	return {.Sample = create("DirectLightTemporalReservoirSample"), .Weight = create("DirectLightTemporalReservoirWeight")};
}

template <typename Parameters> static void BindDirectLightingSurface(FrameGraphBuilder& builder, const RenderFrame& frame, Parameters& parameters, const RenderFrameGraphResources& resources)
{
	const GBufferRenderTargets& gbuffer = resources.Transient.GBuffer;
	parameters->GBufferBaseColor = builder.CreateSRV(gbuffer.BaseColor);
	parameters->GBufferWorldNormal = builder.CreateSRV(gbuffer.WorldNormal);
	parameters->GBufferMaterial = builder.CreateSRV(gbuffer.Material);
	parameters->GBufferSubsurface = builder.CreateSRV(gbuffer.Subsurface);
	parameters->SceneDepth = builder.CreateSRV(resources.Transient.Scene.SceneDepth);
	BindSceneShaderParameters(builder, frame, parameters, resources);

	parameters->DirectLightingEvaluateDiffuse = IsDirectDiffuseActive(gbuffer.BaseColor, resources.Transient.Lighting.DirectDiffuse) ? 1u : 0u;
	parameters->DirectLightingEvaluateSpecular = IsDirectSpecularActive(gbuffer.Material, resources.Transient.Lighting.DirectSpecular) ? 1u : 0u;
	parameters->DirectLightingEvaluateSubsurface = IsDirectSubsurfaceActive(gbuffer.Subsurface, resources.Transient.Lighting.DirectSubsurface) ? 1u : 0u;
	parameters->DirectLightingEvaluateShadows = IsDirectShadowsActive() ? 1u : 0u;
}

static void AddDirectLightReservoirTemporalPass(
    FrameGraphBuilder& builder,
    const RenderFrame& frame,
    ComputeDispatchDesc groupCount,
    const DirectLightTemporalReservoir& working,
    const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<DirectLightReservoirTemporalCS>();
	parameters->TemporalReservoirSample = builder.CreateUAV(working.Sample);
	parameters->TemporalReservoirWeight = builder.CreateUAV(working.Weight);
	parameters->PreviousReservoirSample = builder.CreateSRV(resources.History.DirectLightReservoir.Sample.Previous);
	parameters->PreviousReservoirWeight = builder.CreateSRV(resources.History.DirectLightReservoir.Weight.Previous);
	parameters->PreviousReservoirSurface = builder.CreateSRV(resources.History.DirectLightReservoir.Surface.Previous);
	parameters->GBufferMotionVector = builder.CreateSRV(resources.Transient.GBuffer.MotionVector);

	BindDirectLightingSurface(builder, frame, parameters, resources);

	const bool bSampleHistoryValid = builder.IsTextureHistoryValid(resources.History.DirectLightReservoir.Sample);
	const bool bWeightHistoryValid = bSampleHistoryValid && builder.IsTextureHistoryValid(resources.History.DirectLightReservoir.Weight);
	const bool bSurfaceHistoryValid = bWeightHistoryValid && builder.IsTextureHistoryValid(resources.History.DirectLightReservoir.Surface);

	if (!bSurfaceHistoryValid)
	{
		ViewTemporalUniformData temporal = frame.View.temporalUniform;
		temporal.HistoryValid = 0u;
		parameters->ViewTemporal = temporal;
	}

	builder.Dispatch<DirectLightReservoirTemporalCS>(parameters, groupCount);
}

static void AddDirectLightReservoirSpatialPass(
    FrameGraphBuilder& builder,
    const RenderFrame& frame,
    ComputeDispatchDesc groupCount,
    const DirectLightTemporalReservoir& working,
    const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<DirectLightReservoirSpatialCS>();
	parameters->TemporalReservoirSample = builder.CreateSRV(working.Sample);
	parameters->TemporalReservoirWeight = builder.CreateSRV(working.Weight);
	parameters->CurrentReservoirSample = builder.CreateUAV(resources.History.DirectLightReservoir.Sample.Current);
	parameters->CurrentReservoirWeight = builder.CreateUAV(resources.History.DirectLightReservoir.Weight.Current);
	parameters->CurrentReservoirSurface = builder.CreateUAV(resources.History.DirectLightReservoir.Surface.Current);

	BindDirectLightingSurface(builder, frame, parameters, resources);

	builder.Dispatch<DirectLightReservoirSpatialCS>(parameters, groupCount);
}

static void AddDirectLightingPass(FrameGraphBuilder& builder, const RenderFrame& frame, ComputeDispatchDesc groupCount, const RenderFrameGraphResources& resources)
{
	const LightingRenderTargets& lighting = resources.Transient.Lighting;

	auto& parameters = builder.AllocParameters<DirectLightingCS>();
	parameters->DirectDiffuse = builder.CreateUAV(lighting.DirectDiffuse);
	parameters->DirectSpecular = builder.CreateUAV(lighting.DirectSpecular);
	parameters->DirectSubsurface = builder.CreateUAV(lighting.DirectSubsurface);
	RequireDirectShadowSignal(resources.Transient.ShadowVisibilitySignal.IsValid());
	parameters->ShadowVisibilitySignal = builder.CreateSRV(resources.Transient.ShadowVisibilitySignal);

	parameters->CurrentReservoirSample = builder.CreateSRV(resources.History.DirectLightReservoir.Sample.Current);
	parameters->CurrentReservoirWeight = builder.CreateSRV(resources.History.DirectLightReservoir.Weight.Current);
	BindDirectLightingSurface(builder, frame, parameters, resources);

	builder.Dispatch<DirectLightingCS>(parameters, groupCount);
}

void AddRestirDirectLightingPasses(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderRayTracingScene& rayTracingScene, RenderFrameGraphResources& resources)
{
	CreateDirectLightingRenderTargets(builder, sceneExtent, resources);
	AddDirectLightingClearPass(builder, sceneExtent, resources);
	if (!IsDirectLightingAdmitted())
	{
		return;
	}

	resources.History.DirectLightReservoir = DeclareLightingReservoirHistory(builder, sceneExtent, "DirectLightReservoir");
	const auto working = CreateDirectLightTemporalReservoir(builder, sceneExtent);
	const auto groupsX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const auto groupsY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);
	const ComputeDispatchDesc groupCount{groupsX, groupsY, 1u};

	AddDirectLightReservoirTemporalPass(builder, frame, groupCount, working, resources);
	AddDirectLightReservoirSpatialPass(builder, frame, groupCount, working, resources);
	AddDirectShadowSignalPass(builder, frame, sceneExtent, rayTracingScene, resources);
	AddDirectLightingPass(builder, frame, groupCount, resources);
}
