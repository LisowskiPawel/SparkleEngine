// Indirect lighting: traces one path per pixel and shades with it, or with the path ReSTIR resampled across time and space.

#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/PathTracing/PathLightingParameters.h"
#include "Passes/Lighting/PathTracing/PathLightingSettings.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectSettings.h"
#include "Passes/Lighting/Restir/RestirReservoirResources.h"
#include "Passes/Lighting/Restir/RestirSurfaceParameters.h"
#include "Passes/RayTracing/RayTracingMaterialPipeline.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "ShaderData/FrameUniformData.h"

BEGIN_SHADER_PARAMETER_STRUCT(RestirIndirectParameters, )
	SHADER_PARAMETER_STRUCT_INCLUDE(PathLightingParameters, Lighting)
	SHADER_PARAMETER_STRUCT_INCLUDE(RestirSurfaceParameters, Surface)
END_SHADER_PARAMETER_STRUCT()

class RestirIndirectTemporalCS final : public GlobalShader<RestirIndirectTemporalCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, RestirIndirectTemporalCS)
		SHADER_PARAMETER_STRUCT_INCLUDE(RestirIndirectParameters, Inputs)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferInstanceIdentity)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirSampleTexture)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirWeightTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirSampleTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirWeightTexture)
		SHADER_PARAMETER_STRUCT_INCLUDE(RestirReprojectionParameters, Reprojection)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

class RestirIndirectSpatialCS final : public GlobalShader<RestirIndirectSpatialCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, RestirIndirectSpatialCS)
		SHADER_PARAMETER_STRUCT_INCLUDE(RestirIndirectParameters, Inputs)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, TemporalReservoirSampleTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, TemporalReservoirWeightTexture)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, CurrentReservoirSampleTexture)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, CurrentReservoirWeightTexture)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

class RestirIndirectResolveCS final : public GlobalShader<RestirIndirectResolveCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, RestirIndirectResolveCS)
		SHADER_PARAMETER_STRUCT_INCLUDE(RestirIndirectParameters, Inputs)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferInstanceIdentity)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirSampleTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirWeightTexture)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, IndirectDiffuse)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, IndirectSpecular)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(RestirIndirectTemporalCS, "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectTemporal.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(RestirIndirectSpatialCS, "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectSpatial.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(RestirIndirectResolveCS, "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectResolve.hlsl", "main", Compute);

static void SetRestirIndirectInputs(FrameGraph& graph, RestirIndirectParameters& inputs, const RenderFrame& frame, const GBufferTextures& gbuffer)
{
	BindPathLighting(graph, inputs.Lighting, frame);
	inputs.Surface = BuildRestirSurfaceParameters(gbuffer);
}

static void AddRestirIndirectTemporalPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RestirReservoirTextures& temporalReservoir,
	const RestirReservoirTextures& previousReservoir,
	const GBufferTextures& gbuffer)
{
	auto* parameters = graph.AllocParameters<RestirIndirectTemporalCS>();
	parameters->TemporalReservoirSampleTexture = temporalReservoir.Sample;
	parameters->TemporalReservoirWeightTexture = temporalReservoir.Weight;
	parameters->PreviousReservoirSampleTexture = previousReservoir.Sample;
	parameters->PreviousReservoirWeightTexture = previousReservoir.Weight;
	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	SetRestirIndirectInputs(graph, parameters->Inputs, frame, gbuffer);
	parameters->GBufferInstanceIdentity = gbuffer.InstanceIdentity;
	parameters->Reprojection = BuildRestirReprojectionParameters(gbuffer);
	RestrictRestirHistory(*parameters->Inputs.Lighting.Camera.ViewTemporal, gbuffer, previousReservoir);

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<RestirIndirectTemporalCS>(parameters, groupCount);
}

static void AddRestirIndirectSpatialPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RestirReservoirTextures& temporalReservoir,
	const RestirReservoirTextures& currentReservoir,
	const GBufferTextures& gbuffer)
{
	auto* parameters = graph.AllocParameters<RestirIndirectSpatialCS>();
	parameters->TemporalReservoirSampleTexture = temporalReservoir.Sample;
	parameters->TemporalReservoirWeightTexture = temporalReservoir.Weight;
	parameters->CurrentReservoirSampleTexture = currentReservoir.Sample;
	parameters->CurrentReservoirWeightTexture = currentReservoir.Weight;
	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	SetRestirIndirectInputs(graph, parameters->Inputs, frame, gbuffer);

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<RestirIndirectSpatialCS>(parameters, groupCount);
}

static void AddRestirIndirectResolvePass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RestirReservoirTextures& currentReservoir,
	const IndirectLightingTextures& lighting,
	const GBufferTextures& gbuffer)
{
	auto* parameters = graph.AllocParameters<RestirIndirectResolveCS>();
	parameters->CurrentReservoirSampleTexture = currentReservoir.Sample;
	parameters->CurrentReservoirWeightTexture = currentReservoir.Weight;
	parameters->IndirectDiffuse = lighting.Diffuse;
	parameters->IndirectSpecular = lighting.Specular;
	SetRestirIndirectInputs(graph, parameters->Inputs, frame, gbuffer);
	parameters->GBufferInstanceIdentity = gbuffer.InstanceIdentity;

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<RestirIndirectResolveCS>(parameters, groupCount);
}

IndirectLightingTextures AddRestirIndirectLightingPasses(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, RestirReservoirHistory& history)
{
	const RenderViewportExtent sceneExtent = frame.View.RenderExtent;
	const IndirectLightingTextures lighting = CreateIndirectLightingTextures(graph, sceneExtent);
	const bool bIsIndirectLightingEnabled = IsIndirectLightingEnabled();
	if (!bIsIndirectLightingEnabled)
	{
		return lighting;
	}

	const RestirReservoirTextures previousReservoir = RegisterRestirReservoirHistory(graph, history, sceneExtent, "PreviousRestirIndirectReservoir");
	RestirReservoirTextures reservoir = CreateRestirReservoirTextures(graph, sceneExtent, "RestirIndirectTemporalReservoir");
	AddRestirIndirectTemporalPass(graph, frame, reservoir, previousReservoir, gbuffer);

	if (CVarRestirIndirectSpatialReuse.Get())
	{
		const RestirReservoirTextures temporalReservoir = reservoir;
		reservoir = CreateRestirReservoirTextures(graph, sceneExtent, "RestirIndirectReservoir");
		AddRestirIndirectSpatialPass(graph, frame, temporalReservoir, reservoir, gbuffer);
	}

	if (CVarRestirIndirectTemporalReuse.Get())
	{
		QueueRestirReservoirExtraction(graph, reservoir, history);
	}

	AddRestirIndirectResolvePass(graph, frame, reservoir, lighting, gbuffer);
	return lighting;
}
