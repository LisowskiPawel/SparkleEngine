// Replays the same scatter and light samples when ReSTIR reuses a path seed.

#pragma once

#include "/Engine/Common/Random.hlsli"

namespace PathLighting
{
	// Names the random stream of one path, so a reservoir can store it and any surface can replay it.
	struct Seed
	{
		uint2 PixelCoord;
		uint FrameIndex;
		// Tells the surfaces of one pixel apart: zero for the opaque one, another number for each transparent instance.
		uint SurfaceIndex;
	};

	struct ScatterSamples
	{
		float Lobe;
		float2 Direction;
		float Roulette;
	};

	static const uint ScatterStreamKey = 0x4C495450u;
	static const uint LightStreamKey = 0x5448474Cu;

	// Stands for the surface the path starts from where a stream asks for a bounce.
	static const uint StartingSurface = 0xFFFFu;

	float4 GenerateSamples(Seed seed, uint2 key)
	{
		const uint4 counter = uint4(seed.PixelCoord, seed.FrameIndex, seed.SurfaceIndex);
		const uint4 words = CommonRandom::Philox4x32(counter, key);

		const float sampleX = CommonRandom::OpenUnitInterval(words.x);
		const float sampleY = CommonRandom::OpenUnitInterval(words.y);
		const float sampleZ = CommonRandom::OpenUnitInterval(words.z);
		const float sampleW = CommonRandom::OpenUnitInterval(words.w);
		const float4 samples = float4(sampleX, sampleY, sampleZ, sampleW);
		return samples;
	}

	ScatterSamples GenerateScatterSamples(Seed seed, uint bounceIndex)
	{
		const uint2 key = uint2(bounceIndex, ScatterStreamKey);
		const float4 values = GenerateSamples(seed, key);
		const ScatterSamples samples = {values.x, values.yz, values.w};
		return samples;
	}

	struct LightSamples
	{
		float Candidate;
		float2 Shape;
		float Selection;
	};

	LightSamples GenerateLightSamples(Seed seed, uint bounceIndex, uint candidateIndex)
	{
		const uint2 key = uint2(bounceIndex | (candidateIndex << 16u), LightStreamKey);
		const float4 values = GenerateSamples(seed, key);
		const LightSamples samples = {values.x, values.yz, values.w};
		return samples;
	}
}
