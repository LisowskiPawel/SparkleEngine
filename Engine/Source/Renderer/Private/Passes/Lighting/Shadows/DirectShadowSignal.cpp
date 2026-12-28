// Traces the share of each pixel's selected direct light that reaches it.

#include "Passes/Lighting/Shadows/DirectShadowSignal.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Restir/RestirReservoirResources.h"
#include "Passes/Lighting/SceneLightParameters.h"
#include "Passes/Lighting/Shadows/DirectShadowSignalResources.h"
#include "Passes/Lighting/Shadows/ShadowSettings.h"
#include "Passes/RayTracing/RayTracingMaterialPipeline.h"
#include "Passes/RenderFrame.h"
#include "Passes/RayTracing/RayTracingScenePass.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "Scene/RayTracing/RayTracingScene.h"
#include "ShaderData/RayTracingMaterialPayload.h"
#include "View/ViewShaderParameters.h"

class DirectShadowSignalCS final : public GlobalShader<DirectShadowSignalCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, DirectShadowSignalCS)
		SHADER_PARAMETER_STRUCT_INCLUDE(SceneLightParameters, Lights)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, ShadowVisibilitySignal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirSample)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirWeight)
		SHADER_PARAMETER_STRUCT_INCLUDE(ViewShaderParameters, Camera)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
		SHADER_PARAMETER(std::uint32_t, RayTracedShadowsEnabled)
		SHADER_PARAMETER(float, RayTracedShadowMaxDistance)
		SHADER_PARAMETER_STRUCT_INCLUDE(RayTracingSceneParameters, Tracing)
		SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldVertexNormal)
	END_SHADER_PARAMETER_STRUCT()
};

class DirectShadowSignalRGS final : public GlobalShader<DirectShadowSignalRGS>
{
public:
	using Parameters = DirectShadowSignalCS::Parameters;

	static constexpr ShaderFeatureFlags kShaderFeatures = kSceneTracingShaderFeatures;
	static constexpr RayTracingShaderMetadata kRayTracingMetadata = kRayTracingMaterialShaderMetadata;
};

IMPLEMENT_GLOBAL_SHADER(DirectShadowSignalCS, "/Engine/Passes/Lighting/Shadows/DirectShadowSignal.hlsl", "main", Compute);
IMPLEMENT_GLOBAL_SHADER(DirectShadowSignalRGS, "/Engine/Passes/Lighting/Shadows/DirectShadowSignalPipeline.hlsl", "DirectShadowSignalRayGeneration", RayGeneration);

static void BindDirectShadowSignalParameters(
	FrameGraph& graph,
	DirectShadowSignalCS::Parameters& parameters,
	const RenderFrame& frame,
	FrameGraphTextureHandle signal,
	const RestirReservoirTextures& lightReservoir,
	const GBufferTextures& gbuffer)
{
	parameters.ShadowVisibilitySignal = signal;
	parameters.CurrentReservoirSample = lightReservoir.Sample;
	parameters.CurrentReservoirWeight = lightReservoir.Weight;
	parameters.SceneDepth = gbuffer.SceneDepth;
	parameters.GBufferWorldVertexNormal = gbuffer.WorldVertexNormal;

	parameters.Camera = BuildViewShaderParameters(frame.View);
	BindSceneLights(graph, parameters.Lights, frame.Scene.GpuBuffers.Lighting);
	BindRayTracingScene(graph, parameters.Tracing, frame.Scene);
	parameters.EmissiveEnabled = 0u;

	// A scene without mesh instances has nothing to trace.
	parameters.RayTracedShadowsEnabled = frame.Scene.Geometry.MeshInstances.empty() ? 0u : 1u;
	parameters.RayTracedShadowMaxDistance = CVarRayTracedShadowMaxDistance.Get();
}

FrameGraphTextureHandle AddDirectShadowSignalPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const RayTracingScene& rayTracingScene,
	const RestirReservoirTextures& lightReservoir,
	const GBufferTextures& gbuffer)
{
	const RenderViewportExtent sceneExtent = frame.View.RenderExtent;
	const FrameGraphTextureHandle signal = CreateDirectShadowSignal(graph, sceneExtent);
	const bool bIsDirectShadowsActive = IsDirectShadowsActive();
	if (!bIsDirectShadowsActive)
	{
		return signal;
	}

	auto* parameters = graph.AllocParameters<DirectShadowSignalCS>();
	BindDirectShadowSignalParameters(graph, *parameters, frame, signal, lightReservoir, gbuffer);

	const bool bIsInline = rayTracingScene.GetTraceMode() == RayTracingTraceMode::Inline;
	if (bIsInline)
	{
		const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
		graph.Dispatch<DirectShadowSignalCS>(parameters, groupCount);
		return signal;
	}

	static const auto& registration = GlobalShader<DirectShadowSignalRGS>::GetRegistration();
	static const RayTracingPipelineInitializer pipeline = MakeRayTracingMaterialPipeline(registration);
	graph.TraceRays<DirectShadowSignalRGS>(pipeline, parameters, sceneExtent);
	return signal;
}
