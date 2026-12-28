// Reservoir resampling shared by the ReSTIR passes: streaming candidates and reusing history and neighbours.

#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Random.hlsli"
#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"
#include "/Engine/Passes/GBuffer/PreviousGBufferSurface.hlsli"
#include "/Engine/Resources/FrameUniformData.hlsli"

// The weighted reservoir of Bitterli et al. 2020, "Spatiotemporal Reservoir Resampling", algorithm 2.
struct RestirReservoir
{
	// Encoded by the client; resampling never interprets it.
	float4 PackedSample;
	float WeightSum;
	float TargetPdf;
	float SampleCount;
};

// Each client defines it for its own packed samples, in the role of RTXDI's RAB_GetLightSampleTargetPdfForSurface.
// Previous frame: with the lights as they were when the history was sampled.
float EvaluateRestirTargetPdf(GBufferSurface surface, float4 packedSample, bool bPreviousFrame);

namespace RestirReservoirs
{
	// Bitterli et al. 2020, section 5: neighbours are random points within 30 pixels, because fixed offsets show as
	// artifacts; history counts for at most 20 frames; and a surface is similar when its distance to the camera is
	// within 10 percent and its normal within 25 degrees.
	static const float SpatialRadiusPixels = 30.0f;
	static const float MaxTemporalM = 20.0f;
	static const float RelativeDistanceThreshold = 0.10f;
	static const float NormalCosineThreshold = 0.9063f;

	RestirReservoir Load(Texture2D<float4> samples, Texture2D<float4> weights, int2 pixelCoord)
	{
		const float4 weight = weights.Load(int3(pixelCoord, 0));
		const RestirReservoir reservoir = {samples.Load(int3(pixelCoord, 0)), weight.x, weight.y, weight.z};
		return reservoir;
	}

	float4 PackWeights(RestirReservoir reservoir)
	{
		const float4 weights = float4(reservoir.WeightSum, reservoir.TargetPdf, reservoir.SampleCount, 0.0f);
		return weights;
	}

	bool HasSample(RestirReservoir reservoir)
	{
		const bool bSample = reservoir.WeightSum > 0.0f;
		return bSample;
	}

	// The unbiased contribution weight W of the chosen sample (Bitterli et al. 2020, equation 6). The streamed weights
	// already hold their multiple importance weights, so no sample count divides it.
	float ContributionWeight(RestirReservoir reservoir)
	{
		const float contributionWeight = HasSample(reservoir) ? reservoir.WeightSum / reservoir.TargetPdf : 0.0f;
		return contributionWeight;
	}

	// Bitterli et al. 2020, algorithm 2. The estimate is unbiased when the misWeights of all techniques sum to one
	// for every sample whose target is positive.
	void StreamSample(inout RestirReservoir reservoir, float4 packedSample, float targetPdf, float misWeight, float contributionWeight, float random)
	{
		const float sampleWeight = targetPdf * misWeight * contributionWeight;
		const bool bSampleWeightAtOrBelowLimit = sampleWeight <= 0.0f;
		if (bSampleWeightAtOrBelowLimit)
		{
			return;
		}

		reservoir.WeightSum += sampleWeight;
		const bool bWeightSumAtOrBelowLimit = random * reservoir.WeightSum <= sampleWeight;
		if (bWeightSumAtOrBelowLimit)
		{
			reservoir.PackedSample = packedSample;
			reservoir.TargetPdf = targetPdf;
		}
	}

	// Hashing each coordinate in turn keeps distinct pixels, frames and tags on distinct streams.
	uint BuildSeed(uint2 pixelCoord, uint tag)
	{
		uint seed = CommonRandom::Hash(pixelCoord.x);
		seed = CommonRandom::Hash(seed ^ pixelCoord.y);
		seed = CommonRandom::Hash(seed ^ FrameIndex);
		const uint resolvedSeed = CommonRandom::Hash(seed ^ tag);
		return resolvedSeed;
	}

	bool AreSurfacesCompatible(GBufferSurface surface, GBufferSurface other)
	{
		const bool bSimilarDistance = abs(surface.ViewDistance - other.ViewDistance) <= RelativeDistanceThreshold * surface.ViewDistance;
		const bool bSimilarNormal = dot(surface.NormalWorld, other.NormalWorld) >= NormalCosineThreshold;
		// What a solid shows depends on the exact surface, so no other one can stand in for it, for direct light or paths.
		// The passes that load neighbours rely on it: a G-buffer surface does not know the material slot a solid needs.
		const bool bWithoutSolid = !surface.Material.bRefractive && !other.Material.bRefractive;
		const bool bValidNeighbour = other.bValid && bSimilarDistance;
		const bool bCompatibleSurface = bSimilarNormal && bWithoutSolid;
		const bool bSurfacesCompatible = bValidNeighbour && bCompatibleSurface;
		return bSurfacesCompatible;
	}

	// The balance heuristic between the technique that drew a sample and one other technique.
	float BalanceHeuristic(float targetPdf, float sampleCount, float otherTargetPdf, float otherSampleCount)
	{
		const float weight = targetPdf * sampleCount;
		const float weightSum = weight + otherTargetPdf * otherSampleCount;
		const float balanceHeuristic = weightSum > 0.0f ? weight / weightSum : 0.0f;
		return balanceHeuristic;
	}

	// Even a reprojected pixel sees a slightly different surface, on which a path can carry light it did not carry
	// before. Each sample is therefore balanced by its target on both surfaces (the generalized balance heuristic of
	// Lin et al. 2022, "Generalized Resampled Importance Sampling"). Sample counts alone would lose that light.
	void MergeHistory(inout RestirReservoir reservoir, RestirReservoir history, GBufferSurface surface, GBufferSurface historySurface, float random)
	{
		const float historyCount = min(history.SampleCount, MaxTemporalM);
		const float currentPdfAtHistory = HasSample(reservoir) ? EvaluateRestirTargetPdf(historySurface, reservoir.PackedSample, true) : 0.0f;
		const float historyPdfAtSurface = HasSample(history) ? EvaluateRestirTargetPdf(surface, history.PackedSample, false) : 0.0f;
		const float historyMisWeight = BalanceHeuristic(history.TargetPdf, historyCount, historyPdfAtSurface, reservoir.SampleCount);
		const float historyWeight = ContributionWeight(history);
		reservoir.WeightSum *= BalanceHeuristic(reservoir.TargetPdf, reservoir.SampleCount, currentPdfAtHistory, historyCount);
		StreamSample(reservoir, history.PackedSample, historyPdfAtSurface, historyMisWeight, historyWeight, random);
		reservoir.SampleCount += historyCount;
	}

	void ReuseTemporalHistory(
		inout RestirReservoir reservoir,
		GBufferSurface surface,
		uint2 pixelCoord,
		uint seedTag,
		Texture2D motionVectors,
		Texture2D<float4> historySamples,
		Texture2D<float4> historyWeights)
	{
		int2 historyCoord;
		const bool bReprojectionFailed = HistoryValid == 0u || !MotionVectors::TryReprojectHistoryPixel(pixelCoord, motionVectors, historyCoord);
		if (bReprojectionFailed)
		{
			return;
		}

		const GBufferSurface historySurface = LoadPreviousGBufferSurface(uint2(historyCoord));
		const bool bAreSurfacesCompatible = AreSurfacesCompatible(surface, historySurface);
		if (bAreSurfacesCompatible)
		{
			uint rng = BuildSeed(pixelCoord, seedTag);
			const RestirReservoir history = Load(historySamples, historyWeights, historyCoord);
			const float replacementSample = CommonRandom::Random01(rng);
			MergeHistory(reservoir, history, surface, historySurface, replacementSample);
		}
	}

	int2 SelectSpatialNeighbor(uint2 pixelCoord, inout uint rng)
	{
		const float2 random = CommonRandom::Random02(rng);
		const float angle = TWO_PI * random.x;
		const float cosAngle = cos(angle);
		const float sinAngle = sin(angle);
		const float2 offset = float2(cosAngle, sinAngle) * (SpatialRadiusPixels * sqrt(random.y));
		const float2 pixelOffset = round(offset);
		const int2 spatialNeighbor = int2(pixelCoord) + int2(pixelOffset);
		return spatialNeighbor;
	}

	bool TryLoadCompatibleNeighbor(GBufferSurface surface, int2 neighborCoord, out GBufferSurface neighborSurface)
	{
		neighborSurface = (GBufferSurface) 0;
		const bool bIsPixelInViewport = IsPixelInViewport(neighborCoord);
		if (!bIsPixelInViewport)
		{
			return false;
		}

		neighborSurface = LoadGBufferSurface(uint2(neighborCoord));
		const bool bLoadCompatibleNeighbor = AreSurfacesCompatible(surface, neighborSurface);
		return bLoadCompatibleNeighbor;
	}

	// Defensive pairwise multiple importance sampling: each neighbour is balanced against the pixel's own reservoir,
	// which keeps the whole share of a neighbour that cannot be used (Wyman et al. 2023, "A Gentle Introduction to
	// ReSTIR", section 7.1.3; streamed like RTXDI_StreamNeighborWithPairwiseMIS).
	RestirReservoir ReuseSpatialNeighbors(RestirReservoir canonical, GBufferSurface surface, uint2 pixelCoord, uint seedTag, uint neighborCount, Texture2D<float4> samples, Texture2D<float4> weights)
	{
		const float techniqueShare = 1.0f / float(neighborCount + 1u);
		uint rng = BuildSeed(pixelCoord, seedTag);
		RestirReservoir reservoir = (RestirReservoir) 0;
		reservoir.SampleCount = canonical.SampleCount;
		float canonicalMisWeight = techniqueShare;

		[loop] for (uint neighborIndex = 0u; neighborIndex < neighborCount; ++neighborIndex)
		{
			const int2 neighborCoord = SelectSpatialNeighbor(pixelCoord, rng);
			GBufferSurface neighborSurface;
			const bool bTryLoadCompatibleNeighbor = TryLoadCompatibleNeighbor(surface, neighborCoord, neighborSurface);
			if (!bTryLoadCompatibleNeighbor)
			{
				canonicalMisWeight += techniqueShare;
				continue;
			}

			const RestirReservoir neighbor = Load(samples, weights, neighborCoord);
			const float pairedCount = neighbor.SampleCount * float(neighborCount);
			const float canonicalPdfAtNeighbor = HasSample(canonical) ? EvaluateRestirTargetPdf(neighborSurface, canonical.PackedSample, false) : 0.0f;
			canonicalMisWeight += techniqueShare * BalanceHeuristic(canonical.TargetPdf, canonical.SampleCount, canonicalPdfAtNeighbor, pairedCount);

			const float neighborPdfAtSurface = HasSample(neighbor) ? EvaluateRestirTargetPdf(surface, neighbor.PackedSample, false) : 0.0f;
			const float neighborMisWeight = techniqueShare * BalanceHeuristic(neighbor.TargetPdf, pairedCount, neighborPdfAtSurface, canonical.SampleCount);
			const float neighborWeight = ContributionWeight(neighbor);
			const float neighborSample = CommonRandom::Random01(rng);
			StreamSample(reservoir, neighbor.PackedSample, neighborPdfAtSurface, neighborMisWeight, neighborWeight, neighborSample);
			reservoir.SampleCount += neighbor.SampleCount;
		}

		const float canonicalWeight = ContributionWeight(canonical);
		const float canonicalSample = CommonRandom::Random01(rng);
		StreamSample(reservoir, canonical.PackedSample, canonical.TargetPdf, canonicalMisWeight, canonicalWeight, canonicalSample);
		return reservoir;
	}
}
