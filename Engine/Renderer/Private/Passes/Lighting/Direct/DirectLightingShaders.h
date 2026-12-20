#pragma once

#include "ShaderData/SceneLightingUniformData.h"
#include "ShaderData/ViewTemporalUniformData.h"
#include "ShaderData/ViewCameraUniformData.h"
#include "ShaderData/ViewUniformData.h"
#include "ShaderData/FrameUniformData.h"
#include "ShaderParameters/ShaderParameterStruct.h"
#include "RHI/Public/Shaders/Authoring/GlobalShader.h"
#include "ShaderData/LightGpuData.h"

#define DIRECT_LIGHTING_SURFACE_PARAMETERS()                                \
	SHADER_PARAMETER_CBUFFER(ViewUniformData, View)                         \
	SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)             \
	SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)         \
	SHADER_PARAMETER_CBUFFER(SceneLightingUniformData, SceneLighting)       \
	SHADER_PARAMETER(std::uint32_t, DirectLightingEvaluateDiffuse)          \
	SHADER_PARAMETER(std::uint32_t, DirectLightingEvaluateSpecular)         \
	SHADER_PARAMETER(std::uint32_t, DirectLightingEvaluateSubsurface)       \
	SHADER_PARAMETER(std::uint32_t, DirectLightingEvaluateShadows)          \
	SHADER_PARAMETER_BUFFER_SRV(DirectionalLightGpuData, DirectionalLights) \
	SHADER_PARAMETER_BUFFER_SRV(PointLightGpuData, PointLights)             \
	SHADER_PARAMETER_BUFFER_SRV(SpotLightGpuData, SpotLights)               \
	SHADER_PARAMETER_BUFFER_SRV(RectLightGpuData, RectLights)               \
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferBaseColor)               \
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldNormal)             \
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMaterial)                \
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferSubsurface)              \
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)

class DirectLightReservoirTemporalCS final : public GlobalShader<DirectLightReservoirTemporalCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, DirectLightReservoirTemporalCS)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirSample)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, TemporalReservoirWeight)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirSample)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirWeight)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousReservoirSurface)
	SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	DIRECT_LIGHTING_SURFACE_PARAMETERS()
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMotionVector)
	END_SHADER_PARAMETER_STRUCT()
};

class DirectLightReservoirSpatialCS final : public GlobalShader<DirectLightReservoirSpatialCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, DirectLightReservoirSpatialCS)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, TemporalReservoirSample)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, TemporalReservoirWeight)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, CurrentReservoirSample)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, CurrentReservoirWeight)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, CurrentReservoirSurface)
	SHADER_PARAMETER_CBUFFER(FrameUniformData, Frame)
	DIRECT_LIGHTING_SURFACE_PARAMETERS()
	END_SHADER_PARAMETER_STRUCT()
};

class DirectLightingCS final : public GlobalShader<DirectLightingCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, DirectLightingCS)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DirectDiffuse)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DirectSpecular)
	SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, DirectSubsurface)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirSample)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, CurrentReservoirWeight)
	DIRECT_LIGHTING_SURFACE_PARAMETERS()
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, ShadowVisibilitySignal)
	END_SHADER_PARAMETER_STRUCT()
};

#undef DIRECT_LIGHTING_SURFACE_PARAMETERS
