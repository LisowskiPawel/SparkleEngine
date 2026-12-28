// Draws the sky where the camera sees no geometry.

#include "Passes/Lighting/Sky/Sky.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/RenderFrame.h"
#include "Passes/SceneGraphResources.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "Scene/LightRenderingSettings.h"
#include "ShaderData/SkySampler.h"
#include "ShaderData/SkyUniformData.h"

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

void AddSkyPass(FrameGraph& graph, const RenderFrame& frame, const SceneGraphResources& scene, FrameGraphTextureHandle sceneDepth, FrameGraphTextureHandle sceneColor)
{
	if (!IsSkyRenderingEnabled())
	{
		return;
	}

	auto* parameters = graph.AllocParameters<SkyCS>();
	parameters->SceneColor = sceneColor;
	parameters->SceneDepth = sceneDepth;
	parameters->SkyTexture = scene.Sky;
	parameters->SecondSkyTexture = scene.SecondSky;
	parameters->Sky = MakeSkyUniformData(frame.Scene.Sky);
	parameters->View = frame.View.uniform;
	parameters->ViewCamera = frame.View.cameraUniform;
	parameters->ViewTemporal = frame.View.temporalUniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.renderExtent, 8u, 8u);
	graph.Dispatch<SkyCS>(parameters, groupCount);
}
