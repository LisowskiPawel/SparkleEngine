// Shared raster submission for the G-buffer and back-to-front transparency.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterBinding.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "ShaderData/MaterialTextureMappingData.h"

#include <cstdint>

class FrameGraph;
class GpuMeshCache;
struct FrameGraphRenderTargetBindings;
struct RenderFrame;
struct RhiGraphicsPipelineDesc;
struct ShaderRegistrationDesc;

BEGIN_SHADER_PARAMETER_STRUCT(RasterMaterialParameters, )
	SHADER_PARAMETER(std::uint32_t, MaterialSlot)
	SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, RasterMaterialTextures, MaterialTextureSlots::Count)
	SHADER_PARAMETER_STATIC_SAMPLER(SamplerAniso16xWrap, RhiSamplerDesc{.MaxAnisotropy = RhiSamplerAnisotropy::X16})
END_SHADER_PARAMETER_STRUCT()

// Each pass owns its parameters until execution. The draw loop fills the material on each batch.
struct RasterMeshPixelShader final
{
	const ShaderRegistrationDesc& Registration;
	ShaderParameterView Parameters;
	RasterMaterialParameters& Material;
};

void AddRasterMeshPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	const FrameGraphRenderTargetBindings& attachments,
	const RhiGraphicsPipelineDesc& pipeline,
	RasterMeshPixelShader pixel);
