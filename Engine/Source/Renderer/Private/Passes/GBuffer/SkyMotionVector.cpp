// Gives sky pixels the motion that the turning camera and the turning sky cause, so temporal passes can reproject them.

#include "Passes/GBuffer/SkyMotionVector.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"
#include "Scene/LightRenderingSettings.h"

class SkyMotionVectorCS final : public GlobalShader<SkyMotionVectorCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, SkyMotionVectorCS)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferDeviceZ)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, GBufferMotionVector)
		SHADER_PARAMETER(float, SkyTurnRadians)
		SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
		SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(SkyMotionVectorCS, "/Engine/Passes/GBuffer/SkyMotionVector.hlsl", "main", Compute);

void AddSkyMotionVectorPass(FrameGraph& graph, const RenderFrame& frame, const GBufferTextures& gbuffer)
{
	if (!IsSkyRenderingEnabled())
	{
		return;
	}

	auto* parameters = graph.AllocParameters<SkyMotionVectorCS>();
	parameters->GBufferDeviceZ = gbuffer.DeviceZ;
	parameters->GBufferMotionVector = gbuffer.MotionVector;
	parameters->SkyTurnRadians = frame.Scene.Sky.RotationRadians - frame.Scene.Sky.PreviousRotationRadians;
	parameters->View = frame.View.uniform;
	parameters->ViewCamera = frame.View.cameraUniform;
	parameters->ViewTemporal = frame.View.temporalUniform;

	const auto groupCount = ComputeDispatchDesc::Cover2D(frame.View.renderExtent, 8u, 8u);
	graph.Dispatch<SkyMotionVectorCS>(parameters, groupCount, RhiQueueType::Compute);
}
