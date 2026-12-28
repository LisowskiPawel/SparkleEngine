// Draws the sky where the camera sees no geometry.

#include "Passes/Lighting/Sky/Sky.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/SkySettings.h"
#include "ShaderData/SkySampler.h"
#include "ShaderData/SkyUniformData.h"
#include "Textures/GpuTexture.h"
#include "View/RenderView.h"

class SkyCS final : public GlobalShader<SkyCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
		SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
		SHADER_PARAMETER_CBUFFER(SkyUniformData, Sky)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SkyTexture)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SecondSkyTexture)
		SHADER_PARAMETER_STATIC_SAMPLER(SamplerLinearNoMipWrapClampClamp, kLinearSkySampler)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(SkyCS, "/Engine/Passes/Lighting/Sky/Sky.hlsl", "main", Compute);

static FrameGraphTextureHandle RegisterSkyTexture(FrameGraph& graph, const GpuTexture& texture, const char* name)
{
	const FrameGraphTextureDesc desc = {.Name = name, .Extent = {texture.Width, texture.Height}, .Format = texture.Format};
	const auto handle = graph.RegisterExternalTexture(desc, texture.Resource, texture.ShaderResourceView, RhiResourceState::ShaderResource);
	return handle;
}

void RegisterSkyTextures(FrameGraph& graph, const RenderSky& sky, FrameGraphTextureHandle& primary, FrameGraphTextureHandle& secondary)
{
	primary = RegisterSkyTexture(graph, *sky.Image.Texture, "Sky");
	secondary = RegisterSkyTexture(graph, *sky.SecondImage.Texture, "SecondSky");
}

void AddSkyPass(FrameGraph& graph, const RenderView& view, const RenderSky& sky, FrameGraphTextureHandle sceneDepth, FrameGraphTextureHandle sceneColor)
{
	const bool bIsSkyRenderingEnabled = IsSkyRenderingEnabled();
	if (!bIsSkyRenderingEnabled)
	{
		return;
	}

	auto* parameters = graph.AllocParameters<SkyCS>();
	parameters->SceneColor = sceneColor;
	parameters->SceneDepth = sceneDepth;
	parameters->Sky = MakeSkyUniformData(sky);
	RegisterSkyTextures(graph, sky, parameters->SkyTexture, parameters->SecondSkyTexture);
	parameters->View = view.Uniform;
	parameters->ViewCamera = view.CameraUniform;
	parameters->ViewTemporal = view.TemporalUniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(view.RenderExtent, 8u, 8u);
	graph.Dispatch<SkyCS>(parameters, groupCount);
}
