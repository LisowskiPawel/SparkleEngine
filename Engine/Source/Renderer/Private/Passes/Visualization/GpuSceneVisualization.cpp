// Colors each pixel by the GPU scene instance it shows, for the instance view mode.

#include "Passes/Visualization/GpuSceneVisualization.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class GpuSceneVisualizationCS final : public GlobalShader<GpuSceneVisualizationCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferInstanceIdentity)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(GpuSceneVisualizationCS, "/Engine/Passes/Visualization/GpuSceneVisualization.hlsl", "main", Compute);

void AddGpuSceneVisualizationPass(FrameGraph& graph, RenderViewportExtent sceneExtent, FrameGraphTextureHandle instanceIdentity, FrameGraphTextureHandle sceneColor)
{
	auto* parameters = graph.AllocParameters<GpuSceneVisualizationCS>();
	parameters->SceneColor = sceneColor;
	parameters->GBufferInstanceIdentity = instanceIdentity;

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<GpuSceneVisualizationCS>(parameters, groupCount);
}
