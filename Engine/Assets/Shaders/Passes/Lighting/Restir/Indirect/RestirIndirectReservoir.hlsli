#pragma once

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Random.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoirCommon.hlsli"
#include "/Engine/Passes/Lighting/Restir/Indirect/PathLighting.hlsli"

// Indirect reservoirs store the random stream that produced a path and replay it on the receiving surface.
namespace IndirectReservoir
{
	float4 PackPathSample(uint2 pixelCoord, uint sampleIndex, uint frameIndex)
	{
		// Numeric float payloads keep frame identity exact as two 16-bit words.
		const uint pixelAndSample = pixelCoord.x * RestirReservoirs::InitialCandidateCount + sampleIndex;
		return float4(uint4(pixelAndSample, pixelCoord.y, frameIndex & 0xFFFFu, frameIndex >> 16u));
	}

	PathLighting::Result ReplayPath(GBufferSurface surface, float4 packedSample)
	{
		const uint4 words = uint4(packedSample);
		const uint2 pixelCoord = uint2(words.x / RestirReservoirs::InitialCandidateCount, words.y);
		const uint sampleIndex = words.x % RestirReservoirs::InitialCandidateCount;
		return PathLighting::TraceSurfacePath(surface, pixelCoord, sampleIndex, words.z | (words.w << 16u));
	}

	RestirReservoir BuildInitialReservoir(GBufferSurface surface, uint2 pixelCoord)
	{
		RestirReservoir reservoir = (RestirReservoir) 0;
		uint rng = RestirReservoirs::BuildSeed(pixelCoord, 0x1D1EEC7u);

		[unroll]
		for (uint candidateIndex = 0u; candidateIndex < RestirReservoirs::InitialCandidateCount; ++candidateIndex)
		{
			const float4 candidate = PackPathSample(pixelCoord, candidateIndex, FrameIndex);
			const float targetPdf = EvaluateRestirTargetPdf(surface, candidate);
			RestirReservoirs::StreamSample(reservoir, candidate, targetPdf, 1.0f, 1.0f, CommonRandom::Random01(rng));
		}
		return reservoir;
	}
}

float EvaluateRestirTargetPdf(GBufferSurface surface, float4 packedSample)
{
	const PathLighting::Result path = IndirectReservoir::ReplayPath(surface, packedSample);
	return CommonColor::LuminanceRec709(path.DiffuseContribution + path.SpecularContribution);
}
