#include "Passes/Lighting/Restir/Indirect/RestirIndirectReservoirPasses.h"

#include "Core/Public/Math/MathUtils.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "Passes/Core/ComputeClear.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaderParameters.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaders.h"
#include "Resources/History/FrameHistory.h"
#include "RHI/Public/Formats/PixelFormat.h"

struct RestirIndirectWorkingReservoirs final
{
	FrameGraphTextureHandle TemporalSample = FrameGraphTextureHandle::Invalid();
	FrameGraphTextureHandle TemporalWeight = FrameGraphTextureHandle::Invalid();
};

static RestirIndirectWorkingReservoirs CreateRestirIndirectWorkingReservoirs(FrameGraphBuilder& builder, RenderViewportExtent sceneExtent)
{
	const auto createReservoirTexture = [&](const char* name)
	{
		const FrameGraphTextureDesc desc = FrameGraphTextureDesc::CreateColor(name, sceneExtent.Width, sceneExtent.Height, PixelFormat::R32G32B32A32_Float);
		return builder.CreateTexture(desc);
	};

	return RestirIndirectWorkingReservoirs{
		.TemporalSample = createReservoirTexture("RestirIndirectTemporalReservoirSample"),
		.TemporalWeight = createReservoirTexture("RestirIndirectTemporalReservoirWeight")
	};
}

static void AddRestirIndirectTemporalPass(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
	const RestirIndirectWorkingReservoirs& workingReservoirs,
	const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<RestirIndirectTemporalCS>();
	parameters->TemporalReservoirSampleTexture = builder.CreateUAV(workingReservoirs.TemporalSample);
	parameters->TemporalReservoirWeightTexture = builder.CreateUAV(workingReservoirs.TemporalWeight);
	parameters->PreviousReservoirSampleTexture = builder.CreateSRV(resources.History.RestirIndirectReservoir.Sample.Previous);
	parameters->PreviousReservoirWeightTexture = builder.CreateSRV(resources.History.RestirIndirectReservoir.Weight.Previous);
	parameters->PreviousReservoirSurfaceTexture = builder.CreateSRV(resources.History.RestirIndirectReservoir.Surface.Previous);
	parameters->GBufferMotionVector = builder.CreateSRV(resources.Transient.GBuffer.MotionVector);
	BindRestirIndirectParameters(builder, frame, parameters, resources);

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
	const RestirIndirectWorkingReservoirs& workingReservoirs,
	const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<RestirIndirectSpatialCS>();
	parameters->TemporalReservoirSampleTexture = builder.CreateSRV(workingReservoirs.TemporalSample);
	parameters->TemporalReservoirWeightTexture = builder.CreateSRV(workingReservoirs.TemporalWeight);
	parameters->CurrentReservoirSampleTexture = builder.CreateUAV(resources.History.RestirIndirectReservoir.Sample.Current);
	parameters->CurrentReservoirWeightTexture = builder.CreateUAV(resources.History.RestirIndirectReservoir.Weight.Current);
	parameters->CurrentReservoirSurfaceTexture = builder.CreateUAV(resources.History.RestirIndirectReservoir.Surface.Current);
	BindRestirIndirectParameters(builder, frame, parameters, resources);

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);

	builder.Dispatch<RestirIndirectSpatialCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});
}

void AddRestirIndirectReservoirPasses(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	resources.History.RestirIndirectReservoir = DeclareLightingReservoirHistory(builder, sceneExtent, "RestirIndirectReservoir");
	const RestirIndirectWorkingReservoirs workingReservoirs = CreateRestirIndirectWorkingReservoirs(builder, sceneExtent);
	const FrameGraphReservoirHistoryHandles& history = resources.History.RestirIndirectReservoir;

	AddComputeClearPass(builder, "ClearRestirIndirectTemporalSample", workingReservoirs.TemporalSample, sceneExtent);
	AddComputeClearPass(builder, "ClearRestirIndirectTemporalWeight", workingReservoirs.TemporalWeight, sceneExtent);
	AddComputeClearPass(builder, "ClearRestirIndirectCurrentSample", history.Sample.Current, sceneExtent);
	AddComputeClearPass(builder, "ClearRestirIndirectCurrentWeight", history.Weight.Current, sceneExtent);
	AddComputeClearPass(builder, "ClearRestirIndirectCurrentSurface", history.Surface.Current, sceneExtent);

	AddRestirIndirectTemporalPass(builder, frame, sceneExtent, workingReservoirs, resources);
	AddRestirIndirectSpatialPass(builder, frame, sceneExtent, workingReservoirs, resources);
}
