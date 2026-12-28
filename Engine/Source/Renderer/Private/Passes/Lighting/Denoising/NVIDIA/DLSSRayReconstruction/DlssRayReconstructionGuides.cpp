// Describes each pixel's surface the way DLSS Ray Reconstruction needs it to separate lighting from material detail.

#include "PCH.h"
#include "Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstructionGuides.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingResources.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class DlssRayReconstructionGuidesCS final : public GlobalShader<DlssRayReconstructionGuidesCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
		SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferBaseColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMaterial)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, IndirectSpecular)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DiffuseAlbedoGuide)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SpecularAlbedoGuide)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SpecularHitDistanceGuide)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(DlssRayReconstructionGuidesCS, "/Engine/Passes/Lighting/Denoising/NVIDIA/DLSSRayReconstruction/DlssRayReconstructionGuides.hlsl", "main", Compute);

static DlssRayReconstructionGuides CreateGuides(FrameGraph& graph, RenderViewportExtent extent)
{
	DlssRayReconstructionGuides guides = {
		.DiffuseAlbedo = graph.CreateTexture({.Name = "DlssDiffuseAlbedoGuide", .Extent = extent, .Format = PixelFormat::R8G8B8A8_UNorm}),
		.SpecularAlbedo = graph.CreateTexture({.Name = "DlssSpecularAlbedoGuide", .Extent = extent, .Format = PixelFormat::R16G16B16A16_Float}),
		.SpecularHitDistance = graph.CreateTexture({.Name = "DlssSpecularHitDistanceGuide", .Extent = extent, .Format = PixelFormat::R32_Float})};
	return guides;
}

DlssRayReconstructionGuides AddDlssRayReconstructionGuidesPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, const IndirectLightingTextures& indirect)
{
	const RenderViewportExtent extent = frame.View.RenderExtent;
	const DlssRayReconstructionGuides guides = CreateGuides(graph, extent);

	auto* parameters = graph.AllocParameters<DlssRayReconstructionGuidesCS>();
	parameters->GBufferBaseColor = gbuffer.BaseColor;
	parameters->GBufferWorldNormal = gbuffer.WorldNormal;
	parameters->GBufferMaterial = gbuffer.Material;
	parameters->SceneDepth = gbuffer.SceneDepth;
	parameters->IndirectSpecular = indirect.Specular;
	parameters->DiffuseAlbedoGuide = guides.DiffuseAlbedo;
	parameters->SpecularAlbedoGuide = guides.SpecularAlbedo;
	parameters->SpecularHitDistanceGuide = guides.SpecularHitDistance;
	parameters->View = frame.View.Uniform;
	parameters->ViewCamera = frame.View.CameraUniform;
	parameters->ViewTemporal = frame.View.TemporalUniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(extent, 8u, 8u);
	graph.Dispatch<DlssRayReconstructionGuidesCS>(parameters, groupCount);
	return guides;
}
