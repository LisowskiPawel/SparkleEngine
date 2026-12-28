// Fills the GBuffer by tracing one primary ray per pixel against the scene.

#include "Passes/GBuffer/RayTracing/RayTracingGBufferMesh.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/RayTracing/RayTracingMaterialPipeline.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/RenderFrame.h"
#include "Passes/RayTracing/RayTracingScenePass.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "Scene/Materials/MaterialEmissionSettings.h"
#include "Scene/RayTracing/RayTracingScene.h"
#include "ShaderData/RayTracingMaterialPayload.h"
#include "Shaders/Material/MaterialTextureTableCapacity.hlsli"

class RayTracingGBufferRGS final : public GlobalShader<RayTracingGBufferRGS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferBaseColor)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferWorldPixelNormal)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferWorldVertexNormal)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferMaterial)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferEmissive)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferSubsurface)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferDeviceZ)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferMotionVector)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferInstanceIdentity)
		SHADER_PARAMETER_ACCELERATION_STRUCTURE(SceneTlas)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
		SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
		SHADER_PARAMETER_BUFFER_SRV(VertexData, RayTracingHitVertices)
		SHADER_PARAMETER_BUFFER_SRV(uint32_t, RayTracingHitIndices)
		SHADER_PARAMETER_BUFFER_SRV(RayTracingHitInstance, RayTracingHitInstances)
		SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
		SHADER_PARAMETER_BUFFER_SRV(MaterialShaderData, SceneMaterials)
		SHADER_PARAMETER_BUFFER_SRV(MeshInstanceData, MeshInstances)
		SHADER_PARAMETER_BUFFER_SRV(VertexSkinInfluenceData, SkinInfluences)
		SHADER_PARAMETER_BUFFER_SRV(JointMatrixData, JointMatrices)
		SHADER_PARAMETER_BUFFER_SRV(JointMatrixData, PreviousJointMatrices)
		SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, MaterialTextureTable, MaterialTextureTableFixedCapacity)
	END_SHADER_PARAMETER_STRUCT()

	static constexpr ShaderFeatureFlags kShaderFeatures = kSceneTracingShaderFeatures;
	static constexpr RayTracingShaderMetadata kRayTracingMetadata = kRayTracingMaterialShaderMetadata;
};

class RayTracingGBufferInlineCS final : public GlobalShader<RayTracingGBufferInlineCS>
{
public:
	using Parameters = RayTracingGBufferRGS::Parameters;

	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;
};

IMPLEMENT_GLOBAL_SHADER(RayTracingGBufferInlineCS, "/Engine/Passes/GBuffer/RayTracing/RayTracingGBufferInline.hlsl", "RayTracingGBufferInline", Compute);
IMPLEMENT_GLOBAL_SHADER(RayTracingGBufferRGS, "/Engine/Passes/GBuffer/RayTracing/RayTracingGBufferPipeline.hlsl", "RayTracingGBufferRayGeneration", RayGeneration);

static void BindRayTracingGBufferParameters(FrameGraph& graph, RayTracingGBufferRGS::Parameters& parameters, const RenderFrame& frame, const GBufferTextures& gbuffer)
{
	parameters.GBufferBaseColor = gbuffer.BaseColor;
	parameters.GBufferWorldPixelNormal = gbuffer.WorldPixelNormal;
	parameters.GBufferWorldVertexNormal = gbuffer.WorldVertexNormal;
	parameters.GBufferMaterial = gbuffer.Material;
	parameters.GBufferEmissive = gbuffer.Emissive;
	parameters.GBufferSubsurface = gbuffer.Subsurface;
	parameters.GBufferDeviceZ = gbuffer.DeviceZ;
	parameters.GBufferMotionVector = gbuffer.MotionVector;
	parameters.GBufferInstanceIdentity = gbuffer.InstanceIdentity;

	parameters.View = frame.View.Uniform;
	parameters.ViewCamera = frame.View.CameraUniform;
	parameters.ViewTemporal = frame.View.TemporalUniform;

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
	parameters.PreviousJointMatrices = graph.RegisterExternalBuffer(buffers.Geometry.PreviousJointMatrices, "PreviousJointMatrices");
	parameters.EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;
}

void AddRayTracingGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, const RayTracingScene& rayTracingScene, const GBufferTextures& gbuffer)
{
	auto* parameters = graph.AllocParameters<RayTracingGBufferRGS>();
	BindRayTracingGBufferParameters(graph, *parameters, frame, gbuffer);

	const RenderViewportExtent sceneExtent = frame.View.RenderExtent;
	const bool bIsInline = rayTracingScene.GetTraceMode() == RayTracingTraceMode::Inline;
	if (bIsInline)
	{
		const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
		graph.Dispatch<RayTracingGBufferInlineCS>(parameters, groupCount);
		return;
	}

	static const auto& registration = GlobalShader<RayTracingGBufferRGS>::GetRegistration();
	static const RayTracingPipelineInitializer pipeline = MakeRayTracingMaterialPipeline(registration);
	graph.TraceRays<RayTracingGBufferRGS>(pipeline, parameters, sceneExtent);
}
