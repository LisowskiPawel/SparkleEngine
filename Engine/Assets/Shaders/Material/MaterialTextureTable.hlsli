#pragma once

#include "/Engine/Material/MaterialTextureSlots.hlsli"
#include "/Engine/Material/MaterialTextureTableCapacity.hlsli"
#include "/Engine/Resources/MaterialTextureMappingData.hlsli"

// The nonuniform index must reach the global table: passing the table or one of its textures copies
// descriptors, which loses the qualifier or fails SPIR-V legalization.
Texture2D MaterialTextureTable[MaterialTextureTableFixedCapacity] : register(t0, space1);

namespace MaterialTextures
{
	uint ResolveTextureIndex(uint4 textureIndices0, uint4 textureIndices1, uint textureSlot)
	{
		return textureSlot < 4u ? textureIndices0[textureSlot] : textureIndices1[textureSlot - 4u];
	}

	int AddressTexel(int texel, uint extent, uint mode)
	{
		const int size = int(extent);
		if (mode == AddressClampToEdge)
		{
			return clamp(texel, 0, size - 1);
		}
		if (mode == AddressMirroredRepeat)
		{
			const int period = size * 2;
			const int wrapped = ((texel % period) + period) % period;
			return wrapped < size ? wrapped : period - 1 - wrapped;
		}

		return ((texel % size) + size) % size;
	}

	float4 SampleBaseLevelBilinear(uint textureIndex, float2 uv, uint addressModes)
	{
		uint width;
		uint height;
		MaterialTextureTable[NonUniformResourceIndex(textureIndex)].GetDimensions(width, height);
		const float2 texelPosition = uv * float2(width, height) - 0.5f;
		const int2 first = int2(floor(texelPosition));
		const float2 weight = frac(texelPosition);
		const uint addressU = addressModes & 3u;
		const uint addressV = (addressModes >> 2u) & 3u;
		const int firstU = AddressTexel(first.x, width, addressU);
		const int firstV = AddressTexel(first.y, height, addressV);
		const int nextU = AddressTexel(first.x + 1, width, addressU);
		const int nextV = AddressTexel(first.y + 1, height, addressV);
		const int2 p00 = int2(firstU, firstV);
		const int2 p10 = int2(nextU, firstV);
		const int2 p01 = int2(firstU, nextV);
		const int2 p11 = int2(p10.x, p01.y);

		const float4 texel00 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(p00, 0));
		const float4 texel10 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(p10, 0));
		const float4 texel01 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(p01, 0));
		const float4 texel11 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(p11, 0));
		const float4 row0 = lerp(texel00, texel10, weight.x);
		const float4 row1 = lerp(texel01, texel11, weight.x);
		return lerp(row0, row1, weight.y);
	}
}
