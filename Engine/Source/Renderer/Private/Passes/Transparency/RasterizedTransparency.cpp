// Draws the transparent meshes from back to front and blends them over the lit image.

#include "Passes/Transparency/RasterizedTransparency.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/GBuffer/Raster/RasterMeshDraw.h"
#include "Passes/Lighting/PathTracing/PathLightingParameters.h"
#include "Passes/RayTracing/RayTracingMaterialPipeline.h"
#include "Passes/RenderFrame.h"
#include "Passes/SceneGraphResources.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "ShaderData/FrameUniformData.h"
#include "ShaderData/MaterialTextureMappingData.h"
#include "View/DepthConvention.h"

#include <span>
#include <utility>
#include <vector>

class RasterizedTransparencyPS final : public GlobalShader<RasterizedTransparencyPS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(Parameters, RasterizedTransparencyPS, PathLightingParameters)
		SHADER_PARAMETER(std::uint32_t, MaterialSlot)
		SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, RasterMaterialTextures, MaterialTextureSlots::Count)
		SHADER_PARAMETER_STATIC_SAMPLER(SamplerAniso16xWrap, RhiSamplerDesc{.MaxAnisotropy = RhiSamplerAnisotropy::X16})
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(RasterizedTransparencyPS, "/Engine/Passes/Transparency/RasterizedTransparencyPS.hlsl", "main", Pixel);

// A double-sided mesh shows its far side through its near side, so it draws its back faces before its front faces.
static std::vector<RasterMeshDraw> PrepareTransparentDraws(const RenderFrame& frame, const RasterMeshDrawPreparation& preparation)
{
	std::vector<RasterMeshDraw> draws;
	for (const MeshInstanceBatch& batch : frame.View.meshBatches.BlendedBatches)
	{
		if (preparation.GetMaterial(batch).bDoubleSided)
		{
			preparation.AppendDraw(batch, RhiCullMode::Front, draws);
		}
		preparation.AppendDraw(batch, RhiCullMode::Back, draws);
	}
	return draws;
}

static void DrawTransparentMeshes(
	PassCommandContext& context,
	const RenderView& view,
	const FrameGraphRenderTargetBindings& attachments,
	std::span<const RasterMeshDraw> draws,
	GBufferVS::Parameters vertexParameters,
	RasterizedTransparencyPS::Parameters pixelParameters)
{
	BeginRasterMeshPass(context, view, attachments);
	const ShaderParameterView parameters[]{{GBufferVS::GetParameterStructDescriptor(), &vertexParameters}, {RasterizedTransparencyPS::GetParameterStructDescriptor(), &pixelParameters}};
	for (const RasterMeshDraw& draw : draws)
	{
		SetVertexDrawParameters(vertexParameters, draw);
		pixelParameters.MaterialSlot = draw.MaterialSlot;
		pixelParameters.RasterMaterialTextures = draw.MaterialTextures;
		RecordRasterMeshDraw(context, draw, parameters);
	}
	context.CommandList.EndRasterPass();
}

void AddRasterizedTransparencyPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	const SceneGraphResources& scene,
	const EmissiveTriangleLightHandles& emissiveTriangles,
	const GBufferTextures& gbuffer,
	FrameGraphTextureHandle sceneColor)
{
	auto* vertexParameters = graph.AllocParameters<GBufferVS>();
	BindGBufferVertexParameters(*vertexParameters, frame, scene.Buffers);
	auto* pixelParameters = graph.AllocParameters<RasterizedTransparencyPS>();
	pixelParameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	BindPathLighting(*pixelParameters, frame, scene, emissiveTriangles);

	FrameGraphRenderTargetBindings attachments{.DepthStencil = {.Handle = gbuffer.DeviceZ}, .bHasDepthStencil = true};
	attachments.Colors[0] = {.Handle = sceneColor};
	attachments.ColorCount = 1u;

	const RhiDepthState depth{.bDepthWriteEnable = false, .DepthFunc = DepthConvention::RasterComparison};
	const RhiGraphicsPipelineDesc passState = graph.ResolveRasterPipelineState(attachments, {.Depth = depth, .Blend = RhiBlendMode::AddOverTransmitted});
	const ShaderRegistrationDesc& pixelShader = GlobalShader<RasterizedTransparencyPS>::GetRegistration();
	const RasterMeshDrawPreparation preparation(frame, gpuMeshCache, graph.GetPipelineStateCache(), pixelShader, passState);
	std::vector<RasterMeshDraw> draws = PrepareTransparentDraws(frame, preparation);

	const ShaderParameterView parameters[]{{GBufferVS::GetParameterStructDescriptor(), vertexParameters}, {RasterizedTransparencyPS::GetParameterStructDescriptor(), pixelParameters}};
	graph.AddRasterPass(
		pixelShader.ShaderName,
		attachments,
		parameters,
		[&frame, attachments, draws = std::move(draws), vertexParameters, pixelParameters](PassCommandContext& context)
		{ DrawTransparentMeshes(context, frame.View, attachments, draws, *vertexParameters, *pixelParameters); });
}
