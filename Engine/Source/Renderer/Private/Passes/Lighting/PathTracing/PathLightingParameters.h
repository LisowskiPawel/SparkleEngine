// The scene, light and path inputs of the shaders that trace light paths.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/Lighting/SceneLightParameters.h"
#include "Passes/RenderFrame.h"
#include "ShaderData/SkySampler.h"
#include "ShaderData/SkyUniformData.h"
#include "Shaders/Material/MaterialTextureTableCapacity.hlsli"

// Shared by every shader that includes PathLighting.hlsli; BindPathLighting fills them.
BEGIN_DERIVED_SHADER_PARAMETER_STRUCT(PathLightingParameters, , SceneLightParameters)
	SHADER_PARAMETER_ACCELERATION_STRUCTURE(SceneTlas)
	SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
	SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
	SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
	SHADER_PARAMETER(std::uint32_t, RayTracedShadowsEnabled)
	SHADER_PARAMETER(float, RayTracedShadowMaxDistance)
	SHADER_PARAMETER_CBUFFER(SkyUniformData, Sky)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SkyTexture)
	SHADER_PARAMETER_TEXTURE_SRV(Texture2D, SecondSkyTexture)
	SHADER_PARAMETER_STATIC_SAMPLER(SamplerLinearNoMipWrapClampClamp, kLinearSkySampler)
	SHADER_PARAMETER_BUFFER_SRV(VertexData, RayTracingHitVertices)
	SHADER_PARAMETER_BUFFER_SRV(uint32_t, RayTracingHitIndices)
	SHADER_PARAMETER_BUFFER_SRV(RayTracingHitInstance, RayTracingHitInstances)
	SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
	SHADER_PARAMETER_BUFFER_SRV(MaterialShaderData, SceneMaterials)
	SHADER_PARAMETER_BUFFER_SRV(MeshInstanceData, MeshInstances)
	SHADER_PARAMETER_BUFFER_SRV(VertexSkinInfluenceData, SkinInfluences)
	SHADER_PARAMETER_BUFFER_SRV(JointMatrixData, JointMatrices)
	SHADER_PARAMETER_BUFFER_SRV(uint32_t, EmissiveTriangleOffsets)
	SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, MaterialTextureTable, MaterialTextureTableFixedCapacity)
	SHADER_PARAMETER(std::uint32_t, PathBounceCount)
	SHADER_PARAMETER(std::uint32_t, PathEvaluateDiffuse)
	SHADER_PARAMETER(std::uint32_t, PathEvaluateSpecular)
	SHADER_PARAMETER(std::uint32_t, PathTraceShadows)
END_SHADER_PARAMETER_STRUCT()

void BindPathLighting(PathLightingParameters& parameters, const RenderFrame& frame, const SceneGraphResources& sceneResources, const EmissiveTriangleLightHandles& emissiveTriangles);
