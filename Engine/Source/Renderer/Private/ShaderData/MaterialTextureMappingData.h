// How a material's textures are addressed and mapped, as the shaders read it.

#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <type_traits>

namespace MaterialTextureSlots
{
	constexpr std::uint32_t BaseColor = 0;
	constexpr std::uint32_t Normal = 1;
	constexpr std::uint32_t Roughness = 2;
	constexpr std::uint32_t Metallic = 3;
	constexpr std::uint32_t Occlusion = 4;
	constexpr std::uint32_t Emissive = 5;
	constexpr std::uint32_t SubsurfaceColor = 6;
	constexpr std::uint32_t SubsurfaceStrength = 7;
	constexpr std::uint32_t Count = 8;
}

struct MaterialTextureMappingData final
{
	DirectX::XMFLOAT4 UvLinear = {1.0f, 0.0f, 0.0f, 1.0f};
	DirectX::XMFLOAT2 UvOffset = {0.0f, 0.0f};
	float Strength = 1.0f;
	std::uint32_t AddressModes = 0u;
};

static_assert(std::is_standard_layout_v<MaterialTextureMappingData>);
static_assert(std::is_trivially_copyable_v<MaterialTextureMappingData>);
static_assert(sizeof(MaterialTextureMappingData) == 32);
