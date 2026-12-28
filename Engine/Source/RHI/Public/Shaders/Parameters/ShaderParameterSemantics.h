// The ways a shader can use one of its parameters.

#pragma once

#include <cstdint>

enum class ShaderParameterSemanticKind : std::uint8_t
{
	ReadTexture,
	ReadBuffer,
	RWTexture,
	RWBuffer,
	UniformData,
	SamplerSet,
	AccelerationStructure,
};
