#ifndef SPARKLE_RESTIR_INDIRECT_RESERVOIR_HLSLI
#define SPARKLE_RESTIR_INDIRECT_RESERVOIR_HLSLI

#include "/Engine/Resources/FrameUniformData.hlsli"

#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Random.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoirCommon.hlsli"
#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"
#include "/Engine/Passes/Lighting/Restir/Indirect/PathLighting.hlsli"

namespace IndirectReservoir
{
	static const float MinTarget = 1.0e-6f;

	struct Candidate
	{
		uint2 RandomPixel;
		uint SampleIndex;
		uint RandomFrameIndex;
	};

	struct Reservoir
	{
		Candidate Selected;
		RestirReservoirCommon::ReservoirWeights Weights;
	};

	bool IsValid(Reservoir reservoir)
	{
		return reservoir.Weights.Valid > 0.5f && reservoir.Weights.Sum > 0.0f && reservoir.Weights.Target > MinTarget && reservoir.Weights.SampleCount > 0.0f;
	}

	float4 PackSample(Reservoir reservoir)
	{
		// Numeric float payloads keep frame identity exact as two 16-bit words.
		const uint pixelAndSample = reservoir.Selected.RandomPixel.x * RestirReservoirCommon::InitialCandidateCount + reservoir.Selected.SampleIndex;
		const uint frameLow = reservoir.Selected.RandomFrameIndex & 0xFFFFu;
		const uint frameHigh = reservoir.Selected.RandomFrameIndex >> 16u;
		return IsValid(reservoir) ? float4(float(pixelAndSample), float(reservoir.Selected.RandomPixel.y), float(frameLow), float(frameHigh)) : 0.0f.xxxx;
	}

	Reservoir UnpackReservoir(float4 samplePayload, float4 weightPayload)
	{
		Reservoir reservoir;
		const uint pixelAndSample = uint(samplePayload.x);
		reservoir.Selected.RandomPixel = uint2(pixelAndSample / RestirReservoirCommon::InitialCandidateCount, uint(samplePayload.y));
		reservoir.Selected.SampleIndex = pixelAndSample % RestirReservoirCommon::InitialCandidateCount;
		reservoir.Selected.RandomFrameIndex = uint(samplePayload.z) | (uint(samplePayload.w) << 16u);
		reservoir.Weights = RestirReservoirCommon::UnpackWeights(weightPayload);
		if (reservoir.Weights.SampleCount <= 0.0f)
		{
			return (Reservoir) 0;
		}
		if (!IsValid(reservoir))
		{
			RestirReservoirCommon::ClearSelectedWeight(reservoir.Weights);
		}
		return reservoir;
	}

	PathLighting::Result EvaluateCandidate(GBufferSurface surface, Candidate candidate)
	{
		return PathLighting::TraceSurfacePath(surface, candidate.RandomPixel, candidate.SampleIndex, candidate.RandomFrameIndex);
	}

	float EvaluateTarget(PathLighting::Result path)
	{
		const float3 contribution = max(path.DiffuseContribution + path.SpecularContribution, 0.0f.xxx);
		const float luminance = CommonColor::LuminanceRec709(contribution);
		return max(luminance, 0.0f);
	}

	void StreamCandidate(inout Reservoir reservoir, Candidate candidate, float target, float random)
	{
		reservoir.Weights.SampleCount += 1.0f;
		if (target <= MinTarget)
		{
			return;
		}

		const bool bSelected = RestirReservoirCommon::SelectWeightedCandidate(reservoir.Weights, target, target, random);
		if (bSelected)
		{
			reservoir.Selected = candidate;
		}
	}

	void CombineReservoir(inout Reservoir reservoir, Reservoir candidateReservoir, GBufferSurface surface, float maxM, float random)
	{
		const float acceptedM = RestirReservoirCommon::AccumulateHistoryCount(reservoir.Weights, candidateReservoir.Weights, maxM);
		if (!IsValid(candidateReservoir))
		{
			return;
		}

		const PathLighting::Result replay = EvaluateCandidate(surface, candidateReservoir.Selected);
		const float target = EvaluateTarget(replay);
		const bool bRejectSmallWeights = false;
		const bool bSelected = RestirReservoirCommon::SelectReusedHistory(reservoir.Weights, candidateReservoir.Weights, acceptedM, target, MinTarget, bRejectSmallWeights, random);
		if (bSelected)
		{
			reservoir.Selected = candidateReservoir.Selected;
		}
	}

	Reservoir BuildInitialReservoir(GBufferSurface surface, uint2 pixelCoord)
	{
		Reservoir reservoir = (Reservoir) 0;
		if (!surface.bValid)
		{
			return reservoir;
		}

		uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x1D1EEC7u);
		[unroll]
		for (uint candidateIndex = 0u; candidateIndex < RestirReservoirCommon::InitialCandidateCount; ++candidateIndex)
		{
			Candidate candidate;
			candidate.RandomPixel = pixelCoord;
			candidate.SampleIndex = candidateIndex;
			candidate.RandomFrameIndex = FrameIndex;
			const PathLighting::Result path = EvaluateCandidate(surface, candidate);
			const float target = EvaluateTarget(path);
			const float selectionSample = CommonRandom::Random01(rng);
			StreamCandidate(reservoir, candidate, target, selectionSample);
		}
		return reservoir;
	}

}

#endif
