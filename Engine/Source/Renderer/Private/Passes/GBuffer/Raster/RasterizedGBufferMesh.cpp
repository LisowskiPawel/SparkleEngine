// Rasterizes the meshes the view sees into the GBuffer.

#include "Passes/GBuffer/Raster/RasterizedGBufferMesh.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/GBuffer/Raster/RasterMeshDraw.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "Scene/Materials/MaterialEmissionSettings.h"
#include "View/DepthConvention.h"

class GBufferPS final : public GlobalShader<GBufferPS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, GBufferPS)
		SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
		SHADER_PARAMETER_STRUCT_INCLUDE(RasterMaterialParameters, Material)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
		SHADER_PARAMETER_BUFFER_SRV(MaterialShaderData, SceneMaterials)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(GBufferPS, "/Engine/Passes/GBuffer/Raster/GBufferPS.hlsl", "main", Pixel);

void AddRasterizedGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const GBufferTextures& gbuffer)
{
	auto* pixelParameters = graph.AllocParameters<GBufferPS>();
	const auto& materials = frame.Scene.Geometry.MaterialTable->GetMaterialBufferView();
	pixelParameters->SceneMaterials = graph.RegisterExternalBuffer(materials, "SceneMaterials");
	pixelParameters->EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;
	pixelParameters->View = frame.View.Uniform;
	pixelParameters->ViewTemporal = frame.View.TemporalUniform;

	constexpr FrameGraphAttachmentLoadAction clear = FrameGraphAttachmentLoadAction::Clear;
	FrameGraphRenderTargetBindings attachments{
		.Colors =
			{{{.Handle = gbuffer.BaseColor, .Load = clear},
				{.Handle = gbuffer.WorldPixelNormal, .Load = clear},
				{.Handle = gbuffer.WorldVertexNormal, .Load = clear},
				{.Handle = gbuffer.Material, .Load = clear},
				{.Handle = gbuffer.Emissive, .Load = clear},
				{.Handle = gbuffer.Subsurface, .Load = clear},
				{.Handle = gbuffer.MotionVector, .Load = clear},
				{.Handle = gbuffer.InstanceIdentity, .Load = clear}}},
		.DepthStencil = {.Handle = gbuffer.DeviceZ, .Load = clear},
		.bHasDepthStencil = true};
	attachments.ColorCount = static_cast<std::uint32_t>(attachments.Colors.size());

	const RhiGraphicsPipelineDesc pipeline{.Depth = {.DepthFunc = DepthConvention::RasterComparison}};

	const ShaderParameterView parameters{GBufferPS::GetParameterStructDescriptor(), pixelParameters};
	const RasterMeshPixelShader pixel{GBufferPS::GetRegistration(), parameters, pixelParameters->Material};

	AddRasterMeshPass(graph, frame, gpuMeshCache, attachments, pipeline, pixel);
}
