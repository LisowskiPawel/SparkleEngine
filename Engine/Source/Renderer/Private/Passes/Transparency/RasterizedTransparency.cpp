// Draws the transparent meshes from back to front and blends them over the lit image.

#include "Passes/Transparency/RasterizedTransparency.h"

#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/GBuffer/Raster/RasterMeshDraw.h"
#include "Passes/Lighting/PathTracing/PathLightingParameters.h"
#include "Passes/RayTracing/RayTracingMaterialPipeline.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "ShaderData/FrameUniformData.h"
#include "View/DepthConvention.h"

class RasterizedTransparencyPS final : public GlobalShader<RasterizedTransparencyPS>
{
public:
	static constexpr ShaderFeatureFlags kShaderFeatures = kInlineSceneTracingShaderFeatures;

	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, RasterizedTransparencyPS)
		SHADER_PARAMETER_STRUCT_INCLUDE(PathLightingParameters, Lighting)
		SHADER_PARAMETER_STRUCT_INCLUDE(RasterMaterialParameters, Material)
		SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(RasterizedTransparencyPS, "/Engine/Passes/Transparency/RasterizedTransparencyPS.hlsl", "main", Pixel);

void AddRasterizedTransparencyPass(FrameGraph& graph, const RenderFrame& frame, const GpuMeshCache& gpuMeshCache, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor)
{
	auto* pixelParameters = graph.AllocParameters<RasterizedTransparencyPS>();
	pixelParameters->Frame = BuildFrameUniformData(frame.FrameId, frame.UnscaledDelta);
	BindPathLighting(graph, pixelParameters->Lighting, frame);

	const FrameGraphRenderTargetBindings attachments{.Colors = {{{.Handle = sceneColor}}}, .ColorCount = 1u, .DepthStencil = {.Handle = gbuffer.DeviceZ}, .bHasDepthStencil = true};

	const RhiDepthState depth{.bDepthWriteEnable = false, .DepthFunc = DepthConvention::RasterComparison};
	const RhiGraphicsPipelineDesc pipeline{.Depth = depth, .Blend = RhiBlendMode::AddOverTransmitted};

	const ShaderParameterView parameters{RasterizedTransparencyPS::GetParameterStructDescriptor(), pixelParameters};
	const RasterMeshPixelShader pixel{RasterizedTransparencyPS::GetRegistration(), parameters, pixelParameters->Material};

	AddRasterMeshPass(graph, frame, gpuMeshCache, attachments, pipeline, pixel);
}
