// How one material texture is addressed: its UV transform, strength and address modes.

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

	float2 TransformUv(float2 uv, MaterialTextureMappingData mapping)
	{
		const float4 uvLinear = mapping.UvLinear;
		const float2 transformUv = float2(uvLinear.x * uv.x + uvLinear.y * uv.y, uvLinear.z * uv.x + uvLinear.w * uv.y) + mapping.UvOffset;
		return transformUv;
	}
}
