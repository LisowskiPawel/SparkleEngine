#include "Passes/Lighting/Restir/Indirect/RestirIndirectReservoirPasses.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/LightingRenderTargets.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaderParameters.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaders.h"
#include "Resources/History/FrameHistory.h"

static void AddRestirIndirectTemporalPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	ComputeDispatchDesc groupCount,
	const LightingReservoirTextures& workingReservoirs,
	const RenderFrameGraphResources& resources)
{
	auto& parameters = graph.AllocParameters<RestirIndirectTemporalCS>();
	parameters->TemporalReservoirSampleTexture = workingReservoirs.Sample;
	parameters->TemporalReservoirWeightTexture = workingReservoirs.Weight;
	parameters->PreviousReservoirSampleTexture = resources.History.RestirIndirectReservoir.Sample.Previous;
	parameters->PreviousReservoirWeightTexture = resources.History.RestirIndirectReservoir.Weight.Previous;
	parameters->PreviousReservoirSurfaceTexture = resources.History.RestirIndirectReservoir.Surface.Previous;
	parameters->GBufferMotionVector = resources.Transient.GBuffer.MotionVector;
	BindRestirIndirectParameters(frame, parameters, resources);

	const bool bSampleHistoryValid = graph.IsTextureHistoryValid(resources.History.RestirIndirectReservoir.Sample);
	const bool bWeightHistoryValid = bSampleHistoryValid && graph.IsTextureHistoryValid(resources.History.RestirIndirectReservoir.Weight);
	const bool bSurfaceHistoryValid = bWeightHistoryValid && graph.IsTextureHistoryValid(resources.History.RestirIndirectReservoir.Surface);

	if (!bSurfaceHistoryValid)
	{
		ViewTemporalUniformData temporal = frame.View.temporalUniform;
		temporal.HistoryValid = 0u;
		parameters->ViewTemporal = temporal;
	}

	graph.Dispatch<RestirIndirectTemporalCS>(parameters, groupCount);
}

static void AddRestirIndirectSpatialPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	ComputeDispatchDesc groupCount,
	const LightingReservoirTextures& workingReservoirs,
	const RenderFrameGraphResources& resources)
{
	auto& parameters = graph.AllocParameters<RestirIndirectSpatialCS>();
	parameters->TemporalReservoirSampleTexture = workingReservoirs.Sample;
	parameters->TemporalReservoirWeightTexture = workingReservoirs.Weight;
	parameters->CurrentReservoirSampleTexture = resources.History.RestirIndirectReservoir.Sample.Current;
	parameters->CurrentReservoirWeightTexture = resources.History.RestirIndirectReservoir.Weight.Current;
	parameters->CurrentReservoirSurfaceTexture = resources.History.RestirIndirectReservoir.Surface.Current;
	BindRestirIndirectParameters(frame, parameters, resources);

	graph.Dispatch<RestirIndirectSpatialCS>(parameters, groupCount);
}

void AddRestirIndirectReservoirPasses(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	resources.History.RestirIndirectReservoir = DeclareLightingReservoirHistory(graph, sceneExtent, "RestirIndirectReservoir");
	const LightingReservoirTextures workingReservoirs = CreateLightingReservoirTextures(graph, sceneExtent, "RestirIndirectTemporalReservoir");

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	// Both dispatches write their full textures, including pixels without geometry.
	AddRestirIndirectTemporalPass(graph, frame, groupCount, workingReservoirs, resources);
	AddRestirIndirectSpatialPass(graph, frame, groupCount, workingReservoirs, resources);
}
