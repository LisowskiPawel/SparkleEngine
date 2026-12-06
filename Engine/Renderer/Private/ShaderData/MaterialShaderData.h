#pragma once

#include "ShaderData/MaterialTextureMappingData.h"

#include <DirectXMath.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace MaterialShaderFlags
{
	inline constexpr std::uint32_t Emissive = 1u << 5u;
}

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
	std::uint32_t Flags = 0u;
	DirectX::XMUINT4 TextureIndices0 = {UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX};
	DirectX::XMUINT4 TextureIndices1 = {UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX};
	std::array<MaterialTextureMappingData, MaterialTextureSlots::Count> TextureMappings = {};
};

static_assert(std::is_standard_layout_v<MaterialShaderData>);
static_assert(std::is_trivially_copyable_v<MaterialShaderData>);
static_assert(offsetof(MaterialShaderData, TextureMappings) == 104);
static_assert(sizeof(MaterialShaderData) == 360);
