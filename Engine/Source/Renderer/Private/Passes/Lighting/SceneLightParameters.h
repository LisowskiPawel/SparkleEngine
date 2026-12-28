// The lights of the scene as inputs of every shader that samples them.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "ShaderData/EmissiveTriangleData.h"
#include "ShaderData/LightGpuData.h"
#include "ShaderData/SceneLightingUniformData.h"

struct EmissiveTriangleLightHandles;
struct RenderFrame;
struct SceneGraphResources;

// Shared by every shader that includes DirectLightSampling.hlsli; BindSceneLights fills them.
BEGIN_SHADER_PARAMETER_STRUCT(SceneLightParameters, )
	SHADER_PARAMETER_CBUFFER(SceneLightingUniformData, SceneLighting)
	SHADER_PARAMETER_BUFFER_SRV(DirectionalLightGpuData, DirectionalLights)
	SHADER_PARAMETER_BUFFER_SRV(PointLightGpuData, PointLights)
	SHADER_PARAMETER_BUFFER_SRV(SpotLightGpuData, SpotLights)
	SHADER_PARAMETER_BUFFER_SRV(RectLightGpuData, RectLights)
	SHADER_PARAMETER_BUFFER_SRV(EmissiveTriangleData, EmissiveTriangles)
	SHADER_PARAMETER_BUFFER_SRV(float, EmissiveTrianglePowerSums)
	SHADER_PARAMETER_BUFFER_SRV(float, EmissiveBlockPowerSums)
END_SHADER_PARAMETER_STRUCT()

void BindSceneLights(SceneLightParameters& parameters, const RenderFrame& frame, const SceneGraphResources& scene, const EmissiveTriangleLightHandles& emissiveTriangles);
