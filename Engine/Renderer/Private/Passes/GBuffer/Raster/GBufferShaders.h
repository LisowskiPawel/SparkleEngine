#pragma once

#include "ShaderData/ViewTemporalUniformData.h"
#include "ShaderData/ViewCameraUniformData.h"
#include "ShaderData/ViewUniformData.h"
#include "ShaderParameters/ShaderParameterStruct.h"
#include "RHI/Public/Shaders/Authoring/GlobalShader.h"

#include "ShaderData/MeshInstanceShaderData.h"
#include "ShaderData/MaterialShaderData.h"
#include "ShaderData/MaterialTextureMappingData.h"

class GBufferVS final : public GlobalShader<GBufferVS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, GBufferVS)
		SHADER_PARAMETER_CBUFFER(ViewCameraUniformData, ViewCamera)
		SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
		SHADER_PARAMETER(std::uint32_t, FirstInstance)
		SHADER_PARAMETER_BUFFER_SRV(MeshInstanceData, MeshInstances)
		SHADER_PARAMETER_BUFFER_SRV(uint32_t, MeshInstanceSlots)
		SHADER_PARAMETER_EXTERNAL_BUFFER_SRV(SkinInfluences)
		SHADER_PARAMETER_BUFFER_SRV(JointMatrixData, JointMatrices)
		SHADER_PARAMETER_BUFFER_SRV(JointMatrixData, PreviousJointMatrices)
	END_SHADER_PARAMETER_STRUCT()
};

class GBufferPS final : public GlobalShader<GBufferPS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, GBufferPS)
	SHADER_PARAMETER(std::uint32_t, EmissiveEnabled)
	SHADER_PARAMETER(std::uint32_t, GBufferWriteInstanceIdentity)
	SHADER_PARAMETER(std::uint32_t, MaterialSlot)
	SHADER_PARAMETER_CBUFFER(ViewUniformData, View)
	SHADER_PARAMETER_CBUFFER(ViewTemporalUniformData, ViewTemporal)
	SHADER_PARAMETER_BUFFER_SRV(MaterialShaderData, SceneMaterials)
	SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, RasterMaterialTextures, MaterialTextureSlots::Count)
	SHADER_PARAMETER_STATIC_SAMPLER(SamplerAniso16xWrap, RhiSamplerDesc{.MaxAnisotropy = RhiSamplerAnisotropy::X16})
	END_SHADER_PARAMETER_STRUCT()
};
