// Shows one GBuffer channel as the scene color, for the GBuffer view modes.

#include "Passes/Visualization/GBufferVisualization.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "View/RenderView.h"

class GBufferVisualizationCS final : public GlobalShader<GBufferVisualizationCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferBaseColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldPixelNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldVertexNormal)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMaterial)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferEmissive)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferSubsurface)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(GBufferVisualizationCS, "/Engine/Passes/Visualization/GBufferVisualization.hlsl", "main", Compute);

void AddGBufferVisualizationPass(FrameGraph& graph, const RenderView& view, const GBufferTextures& gbuffer, FrameGraphTextureHandle sceneColor)
{
	auto* parameters = graph.AllocParameters<GBufferVisualizationCS>();
	parameters->SceneColor = sceneColor;
	parameters->GBufferBaseColor = gbuffer.BaseColor;
	parameters->GBufferWorldPixelNormal = gbuffer.WorldPixelNormal;
	parameters->GBufferWorldVertexNormal = gbuffer.WorldVertexNormal;
	parameters->GBufferMaterial = gbuffer.Material;
	parameters->GBufferEmissive = gbuffer.Emissive;
	parameters->GBufferSubsurface = gbuffer.Subsurface;
	parameters->View = view.Uniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(view.RenderExtent, 8u, 8u);
	graph.Dispatch<GBufferVisualizationCS>(parameters, groupCount);
}
