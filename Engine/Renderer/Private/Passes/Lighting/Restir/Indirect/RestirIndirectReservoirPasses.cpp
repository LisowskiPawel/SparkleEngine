#include "Passes/Lighting/Restir/Indirect/RestirIndirectReservoirPasses.h"

#include "Core/Public/Math/MathUtils.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/LightingRenderTargets.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaderParameters.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaders.h"
#include "Resources/History/FrameHistory.h"

static void AddRestirIndirectTemporalPass(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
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

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);

	builder.Dispatch<RestirIndirectTemporalCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});
}

static void AddRestirIndirectSpatialPass(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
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

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);

	builder.Dispatch<RestirIndirectSpatialCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});
}

void AddRestirIndirectReservoirPasses(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	resources.History.RestirIndirectReservoir = DeclareLightingReservoirHistory(builder, sceneExtent, "RestirIndirectReservoir");
	const LightingReservoirTextures workingReservoirs = CreateLightingReservoirTextures(builder, sceneExtent, "RestirIndirectTemporalReservoir");

	// Both dispatches write their full textures, including pixels without geometry.
	AddRestirIndirectTemporalPass(builder, frame, sceneExtent, workingReservoirs, resources);
	AddRestirIndirectSpatialPass(builder, frame, sceneExtent, workingReservoirs, resources);
}
