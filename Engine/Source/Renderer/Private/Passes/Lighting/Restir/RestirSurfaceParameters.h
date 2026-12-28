// Surfaces sampled by both direct and indirect ReSTIR. Only temporal reuse needs the previous surface.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Restir/RestirReservoirResources.h"
#include "ShaderData/ViewTemporalUniformData.h"

BEGIN_SHADER_PARAMETER_STRUCT(RestirSurfaceParameters, )
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferBaseColor)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldPixelNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferWorldVertexNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMaterial)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferSubsurface)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SceneDepth)
END_SHADER_PARAMETER_STRUCT()

BEGIN_SHADER_PARAMETER_STRUCT(RestirReprojectionParameters, )
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferBaseColor)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferWorldPixelNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferWorldVertexNormal)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferMaterial)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousGBufferSubsurface)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, PreviousSceneDepth)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferMotionVector)
END_SHADER_PARAMETER_STRUCT()

inline RestirSurfaceParameters BuildRestirSurfaceParameters(const GBufferTextures& gbuffer)
{
	return {
		.GBufferBaseColor = gbuffer.BaseColor,
		.GBufferWorldPixelNormal = gbuffer.WorldPixelNormal,
		.GBufferWorldVertexNormal = gbuffer.WorldVertexNormal,
		.GBufferMaterial = gbuffer.Material,
		.GBufferSubsurface = gbuffer.Subsurface,
		.SceneDepth = gbuffer.SceneDepth};
}

inline RestirReprojectionParameters BuildRestirReprojectionParameters(const GBufferTextures& gbuffer)
{
	const auto& previous = gbuffer.Previous;
	return {
		.PreviousGBufferBaseColor = previous.BaseColor,
		.PreviousGBufferWorldPixelNormal = previous.WorldPixelNormal,
		.PreviousGBufferWorldVertexNormal = previous.WorldVertexNormal,
		.PreviousGBufferMaterial = previous.Material,
		.PreviousGBufferSubsurface = previous.Subsurface,
		.PreviousSceneDepth = previous.SceneDepth,
		.GBufferMotionVector = gbuffer.MotionVector};
}

inline void RestrictRestirHistory(ViewTemporalUniformData& temporal, const GBufferTextures& gbuffer, const RestirReservoirTextures& reservoir)
{
	if (!reservoir.bValid || !gbuffer.Previous.bValid)
	{
		temporal.HistoryValid = 0u;
	}
}
