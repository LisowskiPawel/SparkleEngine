// Shows one GBuffer channel as the scene color, for the GBuffer view modes.

#include "Passes/Visualization/GBufferVisualization.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class GBufferVisualizationCS final : public GlobalShader<GBufferVisualizationCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferBaseColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldTangent)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMaterial)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferEmissive)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferSubsurface)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(GBufferVisualizationCS, "/Engine/Passes/Visualization/GBufferVisualization.hlsl", "main", Compute);

void AddGBufferVisualizationPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor)
{
	auto* parameters = graph.AllocParameters<GBufferVisualizationCS>();
	parameters->SceneColor = sceneColor;
	parameters->GBufferBaseColor = gbuffer.BaseColor;
	parameters->GBufferWorldNormal = gbuffer.WorldNormal;
	parameters->GBufferWorldTangent = gbuffer.WorldTangent;
	parameters->GBufferMaterial = gbuffer.Material;
	parameters->GBufferEmissive = gbuffer.Emissive;
	parameters->GBufferSubsurface = gbuffer.Subsurface;
	parameters->View = frame.View.uniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.renderExtent, 8u, 8u);
	graph.Dispatch<GBufferVisualizationCS>(parameters, groupCount);
}
