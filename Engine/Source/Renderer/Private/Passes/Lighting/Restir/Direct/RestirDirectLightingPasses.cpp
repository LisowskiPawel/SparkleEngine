// Direct lighting by ReSTIR: picks one light per pixel by resampling across time and space, then shades with it.

#include "Passes/Lighting/Restir/Direct/RestirDirectLightingPasses.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/DirectLightingSettings.h"
#include "Passes/Lighting/Restir/Direct/RestirDirectSettings.h"
#include "Passes/Lighting/Restir/RestirReservoirResources.h"
#include "Passes/Lighting/SceneLightParameters.h"
#include "Passes/Lighting/Shadows/DirectShadowSignal.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "ShaderData/FrameUniformData.h"

// The surface and light inputs all three shaders read; BindDirectLightingSurface fills them.
BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(DirectLightingSurfaceParameters, , SceneLightParameters)
	SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
	SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
	SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferBaseColor)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldPixelNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldVertexNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMaterial)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferSubsurface)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
END_SHADER_PARAMETER_STRUCT()

class RestirDirectTemporalCS final : public GlobalShader<RestirDirectTemporalCS>
{
public:
	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, RestirDirectTemporalCS, DirectLightingSurfaceParameters)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirSample)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirWeight)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirSample)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirWeight)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferBaseColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferWorldPixelNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferWorldVertexNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferMaterial)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferSubsurface)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousSceneDepth)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMotionVector)
	END_SHADER_PARAMETER_STRUCT()
};

class RestirDirectSpatialCS final : public GlobalShader<RestirDirectSpatialCS>
{
public:
	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, RestirDirectSpatialCS, DirectLightingSurfaceParameters)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, TemporalReservoirSample)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, TemporalReservoirWeight)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, CurrentReservoirSample)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, CurrentReservoirWeight)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

class DirectLightingCS final : public GlobalShader<DirectLightingCS>
{
public:
	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, DirectLightingCS, DirectLightingSurfaceParameters)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DirectDiffuse)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DirectSpecular)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DirectSubsurface)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirSample)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirWeight)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, ShadowVisibilitySignal)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(RestirDirectTemporalCS, "/Engine/Passes/Lighting/Restir/Direct/RestirDirectTemporal.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(RestirDirectSpatialCS, "/Engine/Passes/Lighting/Restir/Direct/RestirDirectSpatial.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(DirectLightingCS, "/Engine/Passes/Lighting/Restir/Direct/DirectLighting.hlsl", "main", Compute);

static void BindDirectLightingSurface(FrameGraph& graph, DirectLightingSurfaceParameters& parameters, const RenderFrame& frame, const GBufferTextures& gbuffer)
{
	parameters.GBufferBaseColor = gbuffer.BaseColor;
	parameters.GBufferWorldPixelNormal = gbuffer.WorldPixelNormal;
	parameters.GBufferWorldVertexNormal = gbuffer.WorldVertexNormal;
	parameters.GBufferMaterial = gbuffer.Material;
	parameters.GBufferSubsurface = gbuffer.Subsurface;
	parameters.SceneDepth = gbuffer.SceneDepth;

	parameters.View = frame.View.Uniform;
	parameters.ViewCamera = frame.View.CameraUniform;
	parameters.ViewTemporal = frame.View.TemporalUniform;

	BindSceneLights(graph, parameters, frame.Scene.GpuBuffers.Lighting);
}

static void AddRestirDirectTemporalPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RestirReservoirTextures& temporalReservoir,
	const RestirReservoirTextures& previousReservoir,
	const GBufferTextures& gbuffer)
{
	auto* parameters = graph.AllocParameters<RestirDirectTemporalCS>();
	parameters->TemporalReservoirSample = temporalReservoir.Sample;
	parameters->TemporalReservoirWeight = temporalReservoir.Weight;
	parameters->PreviousReservoirSample = previousReservoir.Sample;
	parameters->PreviousReservoirWeight = previousReservoir.Weight;
	parameters->PreviousGBufferBaseColor = gbuffer.Previous.BaseColor;
	parameters->PreviousGBufferWorldPixelNormal = gbuffer.Previous.WorldPixelNormal;
	parameters->PreviousGBufferWorldVertexNormal = gbuffer.Previous.WorldVertexNormal;
	parameters->PreviousGBufferMaterial = gbuffer.Previous.Material;
	parameters->PreviousGBufferSubsurface = gbuffer.Previous.Subsurface;
	parameters->PreviousSceneDepth = gbuffer.Previous.SceneDepth;
	parameters->GBufferMotionVector = gbuffer.MotionVector;
	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	BindDirectLightingSurface(graph, *parameters, frame, gbuffer);

	const bool bMissingHistory = !previousReservoir.bValid || !gbuffer.Previous.bValid;
	if (bMissingHistory)
	{
		parameters->ViewTemporal->HistoryValid = 0u;
	}

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<RestirDirectTemporalCS>(parameters, groupCount);
}

static void AddRestirDirectSpatialPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RestirReservoirTextures& temporalReservoir,
	const RestirReservoirTextures& currentReservoir,
	const GBufferTextures& gbuffer)
{
	auto* parameters = graph.AllocParameters<RestirDirectSpatialCS>();
	parameters->TemporalReservoirSample = temporalReservoir.Sample;
	parameters->TemporalReservoirWeight = temporalReservoir.Weight;
	parameters->CurrentReservoirSample = currentReservoir.Sample;
	parameters->CurrentReservoirWeight = currentReservoir.Weight;
	parameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	BindDirectLightingSurface(graph, *parameters, frame, gbuffer);

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<RestirDirectSpatialCS>(parameters, groupCount);
}

static DirectLightingTextures AddDirectLightingPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RestirReservoirTextures& reservoir,
	FrameGraphTextureHandle shadowSignal,
	const GBufferTextures& gbuffer)
{
	const DirectLightingTextures lighting = CreateDirectLightingTextures(graph, frame.View.RenderExtent);

	auto* parameters = graph.AllocParameters<DirectLightingCS>();
	parameters->DirectDiffuse = lighting.Diffuse;
	parameters->DirectSpecular = lighting.Specular;
	parameters->DirectSubsurface = lighting.Subsurface;
	parameters->ShadowVisibilitySignal = shadowSignal;
	parameters->CurrentReservoirSample = reservoir.Sample;
	parameters->CurrentReservoirWeight = reservoir.Weight;
	BindDirectLightingSurface(graph, *parameters, frame, gbuffer);

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<DirectLightingCS>(parameters, groupCount);
	return lighting;
}

DirectLightingTextures AddRestirDirectLightingPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RayTracingScene& rayTracingScene,
	const GBufferTextures& gbuffer,
	RestirReservoirHistory& history)
{
	const RenderViewportExtent sceneExtent = frame.View.RenderExtent;
	if (!IsDirectLightingEnabled())
	{
		return CreateDirectLightingTextures(graph, sceneExtent);
	}

	const RestirReservoirTextures previousReservoir = RegisterRestirReservoirHistory(graph, history, sceneExtent, "PreviousDirectLightReservoir");
	RestirReservoirTextures reservoir = CreateRestirReservoirTextures(graph, sceneExtent, "DirectLightTemporalReservoir");
	AddRestirDirectTemporalPass(graph, frame, reservoir, previousReservoir, gbuffer);

	if (CVarRestirDirectSpatialReuse.Get())
	{
		const RestirReservoirTextures temporalReservoir = reservoir;
		reservoir = CreateRestirReservoirTextures(graph, sceneExtent, "DirectLightReservoir");
		AddRestirDirectSpatialPass(graph, frame, temporalReservoir, reservoir, gbuffer);
	}

	if (CVarRestirDirectTemporalReuse.Get())
	{
		QueueRestirReservoirExtraction(graph, reservoir, history);
	}

	const FrameGraphTextureHandle shadowSignal = AddDirectShadowSignalPass(graph, frame, rayTracingScene, reservoir, gbuffer);
	return AddDirectLightingPass(graph, frame, reservoir, shadowSignal, gbuffer);
}
