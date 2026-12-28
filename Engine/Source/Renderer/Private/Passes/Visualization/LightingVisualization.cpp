// Shows one lighting term as the scene color, for the direct and indirect lighting view modes.

#include "Passes/Visualization/LightingVisualization.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/Lighting/Restir/Direct/RestirDirectLightingResources.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingResources.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class LightingVisualizationCS final : public GlobalShader<LightingVisualizationCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, DirectDiffuse)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, DirectSpecular)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, DirectSubsurface)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, IndirectDiffuse)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, IndirectSpecular)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(LightingVisualizationCS, "/Engine/Passes/Visualization/LightingVisualization.hlsl", "main", Compute);

void AddLightingVisualizationPass(FrameGraph& graph, const RenderFrame& frame, const DirectLightingTextures& direct, const IndirectLightingTextures& indirect, FrameGraphTextureHandle sceneColor)
{
	auto* parameters = graph.AllocParameters<LightingVisualizationCS>();
	parameters->SceneColor = sceneColor;
	parameters->DirectDiffuse = direct.Diffuse;
	parameters->DirectSpecular = direct.Specular;
	parameters->DirectSubsurface = direct.Subsurface;
	parameters->IndirectDiffuse = indirect.Diffuse;
	parameters->IndirectSpecular = indirect.Specular;
	parameters->View = frame.View.Uniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<LightingVisualizationCS>(parameters, groupCount);
}
