// Draws the sky where the camera sees no geometry.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "ShaderData/SkySampler.h"
#include "ShaderData/SkyUniformData.h"

class FrameGraph;
struct RenderSky;
struct RenderView;

void AddSkyPass(FrameGraph& graph, const RenderView& view, const RenderSky& sky, FrameGraphTextureHandle sceneDepth, FrameGraphTextureHandle sceneColor);

BEGIN_SHADER_PARAMETER_STRUCT(SkyParameters, )
	SHADER_PARAMETER_CBUFFER(SkyUniformData, Sky)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SkyTexture)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SecondSkyTexture)
	SHADER_PARAMETER_STATIC_SAMPLER(SamplerLinearNoMipWrapClampClamp, kLinearSkySampler)
END_SHADER_PARAMETER_STRUCT()

void BindSky(FrameGraph& graph, SkyParameters& parameters, const RenderSky& sky);
