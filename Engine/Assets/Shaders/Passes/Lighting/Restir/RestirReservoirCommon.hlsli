#ifndef SPARKLE_RESTIR_RESERVOIR_COMMON_HLSLI
#define SPARKLE_RESTIR_RESERVOIR_COMMON_HLSLI

#include "/Engine/Resources/FrameUniformData.hlsli"

#include "/Engine/Common/Random.hlsli"

namespace RestirReservoirCommon
{
	static const uint InitialCandidateCount = 4u;
	static const uint SpatialNeighborCount = 4u;
	static const int2 SpatialOffsets[8] = {int2(1, 0), int2(-1, 0), int2(0, 1), int2(0, -1), int2(2, 1), int2(-2, 1), int2(2, -1), int2(-2, -1)};
	static const float MaxTemporalM = 20.0f;
	static const float MaxSpatialM = 32.0f;
	static const float NormalSimilarityThreshold = 0.85f;
	static const float RelativeDepthThreshold = 0.05f;
	static const float MinimumDepthThreshold = 0.10f;

	struct ReservoirWeights
	{
		float Sum;
		float Target;
		float SampleCount;
		float Valid;
	};

	float4 PackWeights(ReservoirWeights weights)
	{
		return weights.SampleCount > 0.0f ? float4(weights.Sum, weights.Target, weights.SampleCount, weights.Valid) : 0.0f.xxxx;
	}

	ReservoirWeights UnpackWeights(float4 payload)
	{
		const ReservoirWeights weights = {payload.x, payload.y, payload.z, payload.w};
		return weights;
	}

	void ClearSelectedWeight(inout ReservoirWeights weights)
	{
		weights.Sum = 0.0f;
		weights.Target = 0.0f;
		weights.Valid = 0.0f;
	}

	bool SelectWeightedCandidate(inout ReservoirWeights weights, float sampleWeight, float target, float random)
	{
		weights.Sum += sampleWeight;
		const bool bSelected = random * weights.Sum <= sampleWeight;
		if (bSelected)
		{
			weights.Target = target;
			weights.Valid = 1.0f;
		}
		return bSelected;
	}

	float NormalizeWeight(ReservoirWeights weights, float minimumTarget)
	{
		return weights.Sum / max(weights.SampleCount * weights.Target, minimumTarget);
	}

	float AccumulateHistoryCount(inout ReservoirWeights weights, ReservoirWeights previous, float maxM)
	{
		if (previous.SampleCount <= 0.0f)
		{
			return 0.0f;
		}
		const float acceptedM = min(previous.SampleCount, maxM);
		weights.SampleCount += acceptedM;
		return acceptedM;
	}

	bool SelectReusedHistory(inout ReservoirWeights weights,
	                         ReservoirWeights previous,
	                         float acceptedM,
	                         float target,
	                         float minimumTarget,
	                         bool bRejectSmallWeights,
	                         float random)
	{
		if (target <= minimumTarget)
		{
			return false;
		}
		const float historyScale = acceptedM / previous.SampleCount;
		const float sampleWeight = previous.Sum * historyScale * target / max(previous.Target, minimumTarget);
		if (bRejectSmallWeights && sampleWeight <= minimumTarget)
		{
			return false;
		}
		return SelectWeightedCandidate(weights, sampleWeight, target, random);
	}

	uint BuildSeed(uint2 pixelCoord, uint tag)
	{
		uint seed = pixelCoord.x * 1973u;
		seed ^= pixelCoord.y * 9277u;
		seed ^= FrameIndex * 26699u;
		seed ^= tag * 911u;
		return CommonRandom::Hash(seed);
	}

	float4 PackSurface(bool bValid, float3 normalWorld, float viewDistance)
	{
		return bValid ? float4(normalWorld, viewDistance) : 0.0f.xxxx;
	}

	bool IsPackedSurfaceValid(float4 packedSurface)
	{
		return packedSurface.w > 0.0f && dot(packedSurface.xyz, packedSurface.xyz) > 0.25f;
	}

	bool AreSurfacesCompatible(bool bValid, float3 normalWorld, float viewDistance, float4 packedSurface)
	{
		if (!bValid || !IsPackedSurfaceValid(packedSurface))
		{
			return false;
		}

		const float normalSimilarity = dot(normalWorld, normalize(packedSurface.xyz));
		const float depthThreshold = max(MinimumDepthThreshold, viewDistance * RelativeDepthThreshold);
		return normalSimilarity >= NormalSimilarityThreshold && abs(viewDistance - packedSurface.w) <= depthThreshold;
	}
}

#endif
