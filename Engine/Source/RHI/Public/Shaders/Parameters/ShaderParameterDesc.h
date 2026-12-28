// One parameter that C++ declares for a shader, as every module and the shader cooker see it.

#pragma once

#include "RHI/Public/Resources/RhiSamplerDesc.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterSemantics.h"

#include <cstdint>
#include <string>

struct ShaderParameterDesc
{
	std::string Name;
	ShaderParameterSemanticKind Kind = ShaderParameterSemanticKind::ReadTexture;
	RhiSamplerDesc Sampler;
	std::uint32_t ArrayCount = 1;
	std::uint32_t ValueSizeInBytes = 0;
	std::uint64_t ValueLayoutHash = 0;
};
