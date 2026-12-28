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
#include "Shaders/Material/MaterialTextureTableCapacity.hlsli"

class DirectShadowSignalCS final : public GlobalShader<DirectShadowSignalCS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, DirectShadowSignalCS, SceneLightParameters)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, ShadowVisibilitySignal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirSample)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirWeight)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
		SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
		SHADER_PARAMETER(std::uint32_t, RayTracedShadowsEnabled)
		SHADER_PARAMETER(float, RayTracedShadowMaxDistance)
		SHADER_PARAMETER_BUFFER_SRV(VertexData, RayTracingHitVertices)
		SHADER_PARAMETER_BUFFER_SRV(uint32_t, RayTracingHitIndices)
		SHADER_PARAMETER_BUFFER_SRV(RayTracingHitInstance, RayTracingHitInstances)
		SHADER_PARAMETER_BUFFER_SRV(MaterialShaderData, SceneMaterials)
		SHADER_PARAMETER_BUFFER_SRV(MeshInstanceData, MeshInstances)
		SHADER_PARAMETER_BUFFER_SRV(VertexSkinInfluenceData, SkinInfluences)
		SHADER_PARAMETER_BUFFER_SRV(JointMatrixData, JointMatrices)
		SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
		SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, MaterialTextureTable, MaterialTextureTableFixedCapacity)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldVertexNormal)
		SHADER_PARAMETER_ACCELERATION_STRUCTURE(SceneTlas)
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

	parameters.View = frame.View.Uniform;
	parameters.ViewCamera = frame.View.CameraUniform;
	parameters.ViewTemporal = frame.View.TemporalUniform;

	BindSceneLights(graph, parameters, frame.Scene.GpuBuffers.Lighting);

	const auto& buffers = frame.Scene.GpuBuffers;
	const auto hits = RegisterRayTracingHitBuffers(graph, buffers.RayTracing);
	parameters.SceneTlas = RegisterSceneTlas(graph, frame);
	parameters.RayTracingHitVertices = hits.Vertices;
	parameters.RayTracingHitIndices = hits.Indices;
	parameters.RayTracingHitInstances = hits.Instances;
	parameters.SkinInfluences = hits.SkinInfluences;
	parameters.MeshInstances = graph.RegisterExternalBuffer(buffers.Geometry.MeshInstances, "MeshInstances");
	parameters.JointMatrices = graph.RegisterExternalBuffer(buffers.Geometry.JointMatrices, "JointMatrices");
	parameters.SceneMaterials = graph.RegisterExternalBuffer(buffers.Materials, "SceneMaterials");
	parameters.MaterialTextureTable = frame.Scene.MaterialTable->GetTextureTable();
	parameters.EmissiveEnabled = 0u;

	// A scene without mesh instances has nothing to trace.
	parameters.RayTracedShadowsEnabled = frame.Scene.MeshInstances.empty() ? 0u : 1u;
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
