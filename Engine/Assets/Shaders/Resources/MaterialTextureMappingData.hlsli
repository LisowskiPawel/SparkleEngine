#pragma once

struct MaterialTextureMappingData
{
	float4 UvLinear;
	float2 UvOffset;
	float Strength;
	uint AddressModes;
};

namespace MaterialTextures
{
	static const uint AddressRepeat = 0u;
	static const uint AddressClampToEdge = 1u;
	static const uint AddressMirroredRepeat = 2u;

	uint DecodeAddressMode(uint mode)
	{
		return mode <= AddressMirroredRepeat ? mode : AddressRepeat;
	}

	float2 TransformUv(float2 uv, MaterialTextureMappingData mapping)
	{
		const float4 uvLinear = mapping.UvLinear;
		return float2(uvLinear.x * uv.x + uvLinear.y * uv.y, uvLinear.z * uv.x + uvLinear.w * uv.y) + mapping.UvOffset;
	}
}
