// Rasterizes the meshes the view sees into the GBuffer.

#include "Passes/GBuffer/Raster/RasterizedGBufferMesh.h"

#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/GBuffer/Raster/GBufferVertexShader.h"
#include "Passes/GBuffer/Raster/RasterMeshDraw.h"
#include "Passes/RenderFrame.h"
#include "Passes/SceneGraphResources.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "Scene/Materials/MaterialEmissionSettings.h"
#include "ShaderData/MaterialTextureMappingData.h"
#include "View/DepthConvention.h"

#include <span>
#include <utility>
#include <vector>

class GBufferPS final : public GlobalShader<GBufferPS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, GBufferPS)
		SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
		SHADER_PARAMETER(std::uint32_t, MaterialSlot)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
		SHADER_PARAMETER_BUFFER_SRV(MaterialShaderData, SceneMaterials)
		SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, RasterMaterialTextures, MaterialTextureSlots::Count)
		SHADER_PARAMETER_STATIC_SAMPLER(SamplerAniso16xWrap, RhiSamplerDesc{.MaxAnisotropy = RhiSamplerAnisotropy::X16})
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(GBufferPS, "/Engine/Passes/GBuffer/Raster/GBufferPS.hlsl", "main", Pixel);

static void DrawGBufferMeshes(
	PassCommandContext& context,
	const RenderView& view,
	const FrameGraphRenderTargetBindings& attachments,
	std::span<const RasterMeshDraw> draws,
	GBufferVS::Parameters vertexParameters,
	GBufferPS::Parameters pixelParameters)
{
	BeginRasterMeshPass(context, view, attachments);
	const ShaderParameterView parameters[]{{GBufferVS::GetParameterStructDescriptor(), &vertexParameters}, {GBufferPS::GetParameterStructDescriptor(), &pixelParameters}};
	for (const RasterMeshDraw& draw : draws)
	{
		SetVertexDrawParameters(vertexParameters, draw);
		pixelParameters.MaterialSlot = draw.MaterialSlot;
		pixelParameters.RasterMaterialTextures = draw.MaterialTextures;
		RecordRasterMeshDraw(context, draw, parameters);
	}
	context.CommandList.EndRasterPass();
}

void AddRasterizedGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const SceneGraphResources& sceneResources, const GBufferTextures& gbuffer)
{
	const GpuSceneFrameGraphBuffers& scene = sceneResources.Buffers;
	auto* vertexParameters = graph.AllocParameters<GBufferVS>();
	BindGBufferVertexParameters(*vertexParameters, frame, scene);

	auto* pixelParameters = graph.AllocParameters<GBufferPS>();
	pixelParameters->SceneMaterials = scene.Materials;
	pixelParameters->EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;
	pixelParameters->View = frame.View.uniform;
	pixelParameters->ViewTemporal = frame.View.temporalUniform;

	constexpr FrameGraphAttachmentLoadAction clear = FrameGraphAttachmentLoadAction::Clear;
	FrameGraphRenderTargetBindings attachments{
		.Colors =
			{{{.Handle = gbuffer.BaseColor, .Load = clear},
				{.Handle = gbuffer.WorldNormal, .Load = clear},
				{.Handle = gbuffer.WorldTangent, .Load = clear},
				{.Handle = gbuffer.Material, .Load = clear},
				{.Handle = gbuffer.Emissive, .Load = clear},
				{.Handle = gbuffer.Subsurface, .Load = clear},
				{.Handle = gbuffer.MotionVector, .Load = clear},
				{.Handle = gbuffer.InstanceIdentity, .Load = clear}}},
		.DepthStencil = {.Handle = gbuffer.DeviceZ, .Load = clear},
		.bHasDepthStencil = true};
	attachments.ColorCount = static_cast<std::uint32_t>(attachments.Colors.size());

	const RhiGraphicsPipelineDesc passState = graph.ResolveRasterPipelineState(attachments, {.Depth = {.DepthFunc = DepthConvention::RasterComparison}});
	const RasterMeshDrawPreparation preparation(frame, gpuMeshCache, graph.GetPipelineStateCache(), GlobalShader<GBufferPS>::GetRegistration(), passState);
	std::vector<RasterMeshDraw> draws;
	for (const MeshInstanceBatch& batch : frame.View.meshBatches.Batches)
	{
		const bool bCullBackFaces = !preparation.GetMaterial(batch).bDoubleSided;
		preparation.AppendDraw(batch, bCullBackFaces ? RhiCullMode::Back : RhiCullMode::None, draws);
	}

	const ShaderParameterView parameters[]{{GBufferVS::GetParameterStructDescriptor(), vertexParameters}, {GBufferPS::GetParameterStructDescriptor(), pixelParameters}};
	graph.AddRasterPass(
		GlobalShader<GBufferPS>::GetRegistration().ShaderName,
		attachments,
		parameters,
		[&frame, attachments, draws = std::move(draws), vertexParameters, pixelParameters](PassCommandContext& context)
		{ DrawGBufferMeshes(context, frame.View, attachments, draws, *vertexParameters, *pixelParameters); });
}
