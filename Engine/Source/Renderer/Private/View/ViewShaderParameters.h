// The three constant buffers used by shaders that reproject a view.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "View/RenderView.h"

BEGIN_SHADER_PARAMETER_STRUCT(ViewShaderParameters, )
	SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
	SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
	SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
END_SHADER_PARAMETER_STRUCT()

inline ViewShaderParameters BuildViewShaderParameters(const RenderView& view)
{
	return {.View = view.Uniform, .ViewCamera = view.CameraUniform, .ViewTemporal = view.TemporalUniform};
}
