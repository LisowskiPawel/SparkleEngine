// Indirect lighting: traces one path per pixel and shades with it, or with the path ReSTIR resampled across time and space.

#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/PathTracing/PathLightingParameters.h"
#include "Passes/Lighting/PathTracing/PathLightingSettings.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectSettings.h"
#include "Passes/Lighting/Restir/RestirReservoirResources.h"
#include "Passes/RayTracing/RayTracingMaterialPipeline.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "ShaderData/FrameUniformData.h"

// The surfaces of the G-buffer are where the paths start.
BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(RestirIndirectParameters, , PathLightingParameters)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferBaseColor)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldPixelNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldVertexNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMaterial)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferSubsurface)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
END_SHADER_PARAMETER_STRUCT()

class RestirIndirectTemporalCS final : public GlobalShader<RestirIndirectTemporalCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, RestirIndirectTemporalCS, RestirIndirectParameters)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferInstanceIdentity)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirSampleTexture)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirWeightTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirSampleTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirWeightTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferBaseColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferWorldPixelNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferWorldVertexNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferMaterial)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferSubsurface)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousSceneDepth)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMotionVector)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

class RestirIndirectSpatialCS final : public GlobalShader<RestirIndirectSpatialCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, RestirIndirectSpatialCS, RestirIndirectParameters)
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

	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, RestirIndirectResolveCS, RestirIndirectParameters)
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

static void BindRestirIndirect(FrameGraph& graph, RestirIndirectParameters& parameters, const RenderFrame& frame, const GBufferTextures& gbuffer)
{
	BindPathLighting(graph, parameters, frame);
	parameters.GBufferBaseColor = gbuffer.BaseColor;
	parameters.GBufferWorldPixelNormal = gbuffer.WorldPixelNormal;
	parameters.GBufferWorldVertexNormal = gbuffer.WorldVertexNormal;
	parameters.GBufferMaterial = gbuffer.Material;
	parameters.GBufferSubsurface = gbuffer.Subsurface;
	parameters.SceneDepth = gbuffer.SceneDepth;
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
	parameters->PreviousGBufferBaseColor = gbuffer.Previous.BaseColor;
	parameters->PreviousGBufferWorldPixelNormal = gbuffer.Previous.WorldPixelNormal;
	parameters->PreviousGBufferWorldVertexNormal = gbuffer.Previous.WorldVertexNormal;
	parameters->PreviousGBufferMaterial = gbuffer.Previous.Material;
	parameters->PreviousGBufferSubsurface = gbuffer.Previous.Subsurface;
	parameters->PreviousSceneDepth = gbuffer.Previous.SceneDepth;
	parameters->GBufferMotionVector = gbuffer.MotionVector;
	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	BindRestirIndirect(graph, *parameters, frame, gbuffer);
	parameters->GBufferInstanceIdentity = gbuffer.InstanceIdentity;

	const bool bMissingHistory = !previousReservoir.bValid || !gbuffer.Previous.bValid;
	if (bMissingHistory)
	{
		parameters->ViewTemporal->HistoryValid = 0u;
	}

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
	BindRestirIndirect(graph, *parameters, frame, gbuffer);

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
	BindRestirIndirect(graph, *parameters, frame, gbuffer);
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

	const bool bCVarRestirIndirectSpatialReuse = static_cast<bool>(CVarRestirIndirectSpatialReuse.Get());
	if (bCVarRestirIndirectSpatialReuse)
	{
		const RestirReservoirTextures temporalReservoir = reservoir;
		reservoir = CreateRestirReservoirTextures(graph, sceneExtent, "RestirIndirectReservoir");
		AddRestirIndirectSpatialPass(graph, frame, temporalReservoir, reservoir, gbuffer);
	}

	const bool bCVarRestirIndirectTemporalReuse = static_cast<bool>(CVarRestirIndirectTemporalReuse.Get());
	if (bCVarRestirIndirectTemporalReuse)
	{
		QueueRestirReservoirExtraction(graph, reservoir, history);
	}

	AddRestirIndirectResolvePass(graph, frame, reservoir, lighting, gbuffer);
	return lighting;
}
