// The scene, light and path inputs of the shaders that trace light paths.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/Lighting/SceneLightParameters.h"
#include "Passes/Lighting/Sky/Sky.h"
#include "Passes/RayTracing/RayTracingScenePass.h"
#include "View/ViewShaderParameters.h"

struct RenderFrame;

// Shared by every shader that includes PathLighting.hlsli; BindPathLighting fills them.
BEGIN_SHADER_PARAMETER_STRUCT(PathLightingParameters, )
	SHADER_PARAMETER_STRUCT_INCLUDE(SceneLightParameters, Lights)
	SHADER_PARAMETER_STRUCT_INCLUDE(ViewShaderParameters, Camera)
	SHADER_PARAMETER(std::uint32_t, RayTracedShadowsEnabled)
	SHADER_PARAMETER(float, RayTracedShadowMaxDistance)
	SHADER_PARAMETER_STRUCT_INCLUDE(SkyParameters, Environment)
	SHADER_PARAMETER_STRUCT_INCLUDE(RayTracingSceneParameters, Tracing)
	SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
	SHADER_PARAMETER(std::uint32_t, PathBounceCount)
	SHADER_PARAMETER(std::uint32_t, PathEvaluateDiffuse)
	SHADER_PARAMETER(std::uint32_t, PathEvaluateSpecular)
	SHADER_PARAMETER(std::uint32_t, PathTraceShadows)
END_SHADER_PARAMETER_STRUCT()

void BindPathLighting(FrameGraph& graph, PathLightingParameters& parameters, const RenderFrame& frame);
