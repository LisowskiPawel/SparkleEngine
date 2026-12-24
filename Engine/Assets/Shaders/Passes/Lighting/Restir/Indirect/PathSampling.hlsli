#pragma once

#include "/Engine/Common/Random.hlsli"
#include "/Engine/Common/Color.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"

namespace PathSampling
{
	struct RandomSamples
	{
		float Lobe;
		float2 Direction;
		float Roulette;
	};

	RandomSamples GenerateRandomSamples(uint2 pixelCoord, uint bounceIndex, uint sampleIndex, uint randomFrameIndex)
	{
		const uint4 counter = uint4(pixelCoord, randomFrameIndex, sampleIndex);
		const uint2 key = uint2(bounceIndex, 0x4C495450u);
		const uint4 words = CommonRandom::Philox4x32(counter, key);

		const float lobe = CommonRandom::OpenUnitInterval(words.x);
		const float2 direction = float2(CommonRandom::OpenUnitInterval(words.y), CommonRandom::OpenUnitInterval(words.z));
		const RandomSamples result = {lobe, direction, CommonRandom::OpenUnitInterval(words.w)};
		return result;
	}

	float DiffuseLobeProbability(SurfaceMaterial material)
	{
		const float diffuseWeight = CommonColor::LuminanceRec709(material.DiffuseAlbedo());
		const float totalWeight = diffuseWeight + CommonColor::LuminanceRec709(material.SpecularF0());
		return totalWeight > 0.0f ? diffuseWeight / totalWeight : 0.5f;
	}

	float RussianRouletteSurvivalProbability(float3 throughput, uint bounceIndex)
	{
		if (bounceIndex < 2u)
		{
			return 1.0f;
		}

		return saturate(max(max(throughput.r, throughput.g), throughput.b));
	}
}
