// The lights of the scene as inputs of every shader that samples them.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "ShaderData/LightGpuData.h"
#include "ShaderData/SceneLightingUniformData.h"

class FrameGraph;
struct GpuSceneLightBufferViews;

// Shared by every shader that includes DirectLightSampling.hlsli; BindSceneLights fills them.
BEGIN_SHADER_PARAMETER_STRUCT(SceneLightParameters, )
	SHADER_PARAMETER_CBUFFER(SceneLightingUniformData, SceneLighting)
	SHADER_PARAMETER_BUFFER_SRV(DirectionalLightGpuData, DirectionalLights)
	SHADER_PARAMETER_BUFFER_SRV(PointLightGpuData, PointLights)
	SHADER_PARAMETER_BUFFER_SRV(SpotLightGpuData, SpotLights)
	SHADER_PARAMETER_BUFFER_SRV(RectLightGpuData, RectLights)
END_SHADER_PARAMETER_STRUCT()

void BindSceneLights(FrameGraph& graph, SceneLightParameters& parameters, const GpuSceneLightBufferViews& lights);
