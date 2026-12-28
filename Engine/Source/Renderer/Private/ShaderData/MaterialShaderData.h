// A material as the shaders read it.

#pragma once

#include "ShaderData/MaterialTextureMappingData.h"

#include <DirectXMath.h>
#include <array>
#include <cstdint>

struct MaterialShaderData final
{
	DirectX::XMFLOAT4 BaseColor = {1.0f, 1.0f, 1.0f, 1.0f};
	DirectX::XMFLOAT3 EmissiveColor = {};
	float Metallic = 0.0f;
	float Roughness = 0.5f;
	float F0 = 0.04f;
	float AlphaCutoff = 0.5f;
	std::uint32_t AlphaMode = 0u;
	std::uint32_t TextureFlags = 0u;
	DirectX::XMFLOAT3 SubsurfaceColor = {};
	float SubsurfaceStrength = 0.0f;
	float TransmissionFactor = 0.0f;
	std::uint32_t Flags = 0u;
	std::array<std::uint32_t, MaterialTextureSlots::Count> TextureIndices = {};
	std::array<MaterialTextureMappingData, MaterialTextureSlots::Count> TextureMappings = {};
};

static_assert(sizeof(MaterialShaderData) == 400);
