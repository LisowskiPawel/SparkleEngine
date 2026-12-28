// The scene-wide table of material textures and the bilinear lookup that ray hits sample it with.

#pragma once

#include "/Engine/Material/MaterialTextureSlots.hlsli"
#include "/Engine/Material/MaterialTextureTableCapacity.hlsli"
#include "/Engine/Resources/MaterialTextureMappingData.hlsli"

// The nonuniform index must reach the global table: passing the table or one of its textures copies
// descriptors, which loses the qualifier or fails SPIR-V legalization.
Texture2D MaterialTextureTable[MaterialTextureTableFixedCapacity] : register(t0, space1);

namespace MaterialTextures
{
	int AddressTexel(int texel, uint extent, uint mode)
	{
		const int size = int(extent);
		const bool bClampToEdge = mode == AddressClampToEdge;
		if (bClampToEdge)
		{
			const int computedResolvedAddressTexel = clamp(texel, 0, size - 1);
			return computedResolvedAddressTexel;
		}

		const bool bMirrorRepeat = mode == AddressMirroredRepeat;
		if (bMirrorRepeat)
		{
			const int period = size * 2;
			const int wrapped = ((texel % period) + period) % period;
			const int addressTexel = wrapped < size ? wrapped : period - 1 - wrapped;
			return addressTexel;
		}

		const int resolvedAddressTexel = ((texel % size) + size) % size;
		return resolvedAddressTexel;
	}

	// Ray hits have no screen-space derivatives, so they filter the most detailed mip by hand.
	float4 SampleBaseLevelBilinear(uint textureIndex, float2 uv, uint addressModes)
	{
		uint width;
		uint height;
		MaterialTextureTable[NonUniformResourceIndex(textureIndex)].GetDimensions(width, height);

		const float2 texelPosition = uv * float2(width, height) - 0.5f;
		const float2 firstTexel = floor(texelPosition);
		const int2 first = int2(firstTexel);
		const float2 weight = frac(texelPosition);

		const uint addressU = addressModes & 3u;
		const uint addressV = (addressModes >> 2u) & 3u;
		const int firstU = AddressTexel(first.x, width, addressU);
		const int firstV = AddressTexel(first.y, height, addressV);
		const int nextU = AddressTexel(first.x + 1, width, addressU);
		const int nextV = AddressTexel(first.y + 1, height, addressV);

		const float4 texel00 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(firstU, firstV, 0));
		const float4 texel10 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(nextU, firstV, 0));
		const float4 texel01 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(firstU, nextV, 0));
		const float4 texel11 = MaterialTextureTable[NonUniformResourceIndex(textureIndex)].Load(int3(nextU, nextV, 0));

		const float4 row0 = lerp(texel00, texel10, weight.x);
		const float4 row1 = lerp(texel01, texel11, weight.x);
		const float4 baseLevelBilinear = lerp(row0, row1, weight.y);
		return baseLevelBilinear;
	}
}
