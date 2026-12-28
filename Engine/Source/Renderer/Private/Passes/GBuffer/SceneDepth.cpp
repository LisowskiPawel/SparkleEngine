// Derives linear scene depth from the GBuffer's device depth.

#include "Passes/GBuffer/SceneDepth.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"

class SceneDepthCS final : public GlobalShader<SceneDepthCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferDeviceZ)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneDepth)
		SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(SceneDepthCS, "/Engine/Passes/GBuffer/SceneDepth.hlsl", "main", Compute);

void AddSceneDepthPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer)
{
	auto* parameters = graph.AllocParameters<SceneDepthCS>();
	parameters->GBufferDeviceZ = gbuffer.DeviceZ;
	parameters->SceneDepth = gbuffer.SceneDepth;
	parameters->ViewCamera = frame.View.CameraUniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.RenderExtent, 8u, 8u);
	graph.Dispatch<SceneDepthCS>(parameters, groupCount, RhiQueueType::Compute);
}
