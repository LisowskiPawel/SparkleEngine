#include "Passes/Lighting/Restir/Indirect/RestirIndirectReservoirPasses.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/LightingRenderTargets.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaderParameters.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaders.h"
#include "Resources/History/FrameHistory.h"

static void AddRestirIndirectTemporalPass(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	ComputeDispatchDesc groupCount,
	const LightingReservoirTextures& workingReservoirs,
	const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<RestirIndirectTemporalCS>();
	parameters->TemporalReservoirSampleTexture = workingReservoirs.Sample;
	parameters->TemporalReservoirWeightTexture = workingReservoirs.Weight;
	parameters->PreviousReservoirSampleTexture = resources.History.RestirIndirectReservoir.Sample.Previous;
	parameters->PreviousReservoirWeightTexture = resources.History.RestirIndirectReservoir.Weight.Previous;
	parameters->PreviousReservoirSurfaceTexture = resources.History.RestirIndirectReservoir.Surface.Previous;
	parameters->GBufferMotionVector = resources.Transient.GBuffer.MotionVector;
	BindRestirIndirectParameters(frame, parameters, resources);

	const bool bSampleHistoryValid = builder.IsTextureHistoryValid(resources.History.RestirIndirectReservoir.Sample);
	const bool bWeightHistoryValid = bSampleHistoryValid && builder.IsTextureHistoryValid(resources.History.RestirIndirectReservoir.Weight);
	const bool bSurfaceHistoryValid = bWeightHistoryValid && builder.IsTextureHistoryValid(resources.History.RestirIndirectReservoir.Surface);

	if (!bSurfaceHistoryValid)
	{
		ViewTemporalUniformData temporal = frame.View.temporalUniform;
		temporal.HistoryValid = 0u;
		parameters->ViewTemporal = temporal;
	}

	builder.Dispatch<RestirIndirectTemporalCS>(parameters, groupCount);
}

static void AddRestirIndirectSpatialPass(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	ComputeDispatchDesc groupCount,
	const LightingReservoirTextures& workingReservoirs,
	const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<RestirIndirectSpatialCS>();
	parameters->TemporalReservoirSampleTexture = workingReservoirs.Sample;
	parameters->TemporalReservoirWeightTexture = workingReservoirs.Weight;
	parameters->CurrentReservoirSampleTexture = resources.History.RestirIndirectReservoir.Sample.Current;
	parameters->CurrentReservoirWeightTexture = resources.History.RestirIndirectReservoir.Weight.Current;
	parameters->CurrentReservoirSurfaceTexture = resources.History.RestirIndirectReservoir.Surface.Current;
	BindRestirIndirectParameters(frame, parameters, resources);

	builder.Dispatch<RestirIndirectSpatialCS>(parameters, groupCount);
}

void AddRestirIndirectReservoirPasses(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	resources.History.RestirIndirectReservoir = DeclareLightingReservoirHistory(builder, sceneExtent, "RestirIndirectReservoir");
	const LightingReservoirTextures workingReservoirs = CreateLightingReservoirTextures(builder, sceneExtent, "RestirIndirectTemporalReservoir");

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	// Both dispatches write their full textures, including pixels without geometry.
	AddRestirIndirectTemporalPass(builder, frame, groupCount, workingReservoirs, resources);
	AddRestirIndirectSpatialPass(builder, frame, groupCount, workingReservoirs, resources);
}
