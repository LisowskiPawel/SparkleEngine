#pragma once

#include "/Engine/Resources/FrameUniformData.hlsli"
#include "/Engine/Common/Random.hlsli"
#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"

struct RestirReservoir
{
	// Encoded by the application; resampling never interprets it.
	float4 PackedSample;
	float WeightSum;
	float TargetPdf;
	float SampleCount;
};

// Application bridge in the role of RTXDI's RAB_GetLightTargetPdfForSurface.
// Every shader that resamples defines it for its own packed samples.
float EvaluateRestirTargetPdf(GBufferSurface surface, float4 packedSample);

namespace RestirReservoirs
{
	static const uint InitialCandidateCount = 4u;
	static const uint SpatialNeighborCount = 4u;
	static const int2 SpatialOffsets[8] = {int2(1, 0), int2(-1, 0), int2(0, 1), int2(0, -1), int2(2, 1), int2(-2, 1), int2(2, -1), int2(-2, -1)};
	static const float MaxTemporalM = 20.0f;
	static const float MaxSpatialM = 32.0f;
	static const float MinTargetPdf = 1.0e-6f;
	static const float NormalSimilarityThreshold = 0.85f;
	static const float RelativeDepthThreshold = 0.05f;
	static const float MinimumDepthThreshold = 0.10f;

	RestirReservoir Load(Texture2D<float4> samples, Texture2D<float4> weights, int2 pixelCoord)
	{
		const float4 weight = weights.Load(int3(pixelCoord, 0));
		const RestirReservoir reservoir = {samples.Load(int3(pixelCoord, 0)), weight.x, weight.y, weight.z};
		return reservoir;
	}

	float4 PackWeights(RestirReservoir reservoir)
	{
		return float4(reservoir.WeightSum, reservoir.TargetPdf, reservoir.SampleCount, 0.0f);
	}

	bool HasSample(RestirReservoir reservoir)
	{
		return reservoir.WeightSum > 0.0f;
	}

	float ContributionWeight(RestirReservoir reservoir)
	{
		return reservoir.WeightSum / max(reservoir.SampleCount * reservoir.TargetPdf, MinTargetPdf);
	}

	void StreamSample(inout RestirReservoir reservoir, float4 packedSample, float targetPdf, float inverseSourcePdf, float sampleCount, float random)
	{
		reservoir.SampleCount += sampleCount;
		if (targetPdf <= MinTargetPdf)
		{
			return;
		}

		const float sampleWeight = targetPdf * inverseSourcePdf * sampleCount;
		reservoir.WeightSum += sampleWeight;
		if (random * reservoir.WeightSum <= sampleWeight)
		{
			reservoir.PackedSample = packedSample;
			reservoir.TargetPdf = targetPdf;
		}
	}

	void Combine(inout RestirReservoir reservoir, RestirReservoir candidate, GBufferSurface surface, float maxM, float random)
	{
		const float targetPdf = HasSample(candidate) ? EvaluateRestirTargetPdf(surface, candidate.PackedSample) : 0.0f;
		StreamSample(reservoir, candidate.PackedSample, targetPdf, ContributionWeight(candidate), min(candidate.SampleCount, maxM), random);
	}

	uint BuildSeed(uint2 pixelCoord, uint tag)
	{
		// Hashing each coordinate in turn keeps distinct pixels, frames and tags on distinct streams.
		uint seed = CommonRandom::Hash(pixelCoord.x);
		seed = CommonRandom::Hash(seed ^ pixelCoord.y);
		seed = CommonRandom::Hash(seed ^ FrameIndex);
		return CommonRandom::Hash(seed ^ tag);
	}

	float4 PackSurface(GBufferSurface surface)
	{
		return float4(surface.NormalWorld, surface.ViewDistance);
	}

	bool AreSurfacesCompatible(GBufferSurface surface, float4 packedSurface)
	{
		// Sky pixels store a zero normal and distance.
		if (packedSurface.w <= 0.0f)
		{
			return false;
		}

		const float normalSimilarity = dot(surface.NormalWorld, normalize(packedSurface.xyz));
		const float depthThreshold = max(MinimumDepthThreshold, surface.ViewDistance * RelativeDepthThreshold);
		return normalSimilarity >= NormalSimilarityThreshold && abs(surface.ViewDistance - packedSurface.w) <= depthThreshold;
	}

	void ReuseTemporalHistory(
	    inout RestirReservoir reservoir,
	    GBufferSurface surface,
	    uint2 pixelCoord,
	    uint seedTag,
	    Texture2D motionVectors,
	    Texture2D<float4> historySamples,
	    Texture2D<float4> historyWeights,
	    Texture2D<float4> historySurfaces)
	{
		int2 historyCoord;
		if (HistoryValid == 0u || !MotionVectors::TryReprojectHistoryPixel(pixelCoord, motionVectors, historyCoord))
		{
			return;
		}

		if (AreSurfacesCompatible(surface, historySurfaces.Load(int3(historyCoord, 0))))
		{
			uint rng = BuildSeed(pixelCoord, seedTag);
			Combine(reservoir, Load(historySamples, historyWeights, historyCoord), surface, MaxTemporalM, CommonRandom::Random01(rng));
		}
	}

	void ReuseSpatialNeighbors(inout RestirReservoir reservoir, GBufferSurface surface, uint2 pixelCoord, Texture2D<float4> samples, Texture2D<float4> weights)
	{
		uint rng = BuildSeed(pixelCoord, 0x5A71A1u);
		const uint offsetStart = uint(CommonRandom::Random01(rng) * 8.0f) & 7u;

		[unroll]
		for (uint sampleIndex = 0u; sampleIndex < SpatialNeighborCount; ++sampleIndex)
		{
			const int2 neighborCoord = int2(pixelCoord) + SpatialOffsets[(offsetStart + sampleIndex * 2u) & 7u];
			const bool bInViewport = IsPixelInViewport(neighborCoord);
			if (bInViewport && AreSurfacesCompatible(surface, PackSurface(LoadGBufferSurface(uint2(neighborCoord)))))
			{
				Combine(reservoir, Load(samples, weights, neighborCoord), surface, MaxSpatialM, CommonRandom::Random01(rng));
			}
		}
	}
}
