// The vertex shader that places scene meshes on screen, for the opaque and the transparent raster pass.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Shaders/GlobalShader.h"

struct GpuSceneFrameGraphBuffers;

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

// Everything but the first instance and the skin influences, which each draw sets.
void BindGBufferVertexParameters(GBufferVS::Parameters& parameters, const RenderFrame& frame, const GpuSceneFrameGraphBuffers& scene);
