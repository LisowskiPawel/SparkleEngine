#pragma once

#include "RHI/Public/Shaders/Authoring/GlobalShader.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"

class GpuSceneVisualizationCS final : public GlobalShader<GpuSceneVisualizationCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters,)
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferInstanceIdentity)
	END_SHADER_PARAMETER_STRUCT()
};
