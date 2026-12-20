#ifndef SPARKLE_DIRECT_LIGHT_RESERVOIR_DATA_HLSLI
#define SPARKLE_DIRECT_LIGHT_RESERVOIR_DATA_HLSLI

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoirCommon.hlsli"

namespace DirectReservoir
{
	static const float MinPdf = 1.0e-6f;

	struct Reservoir
	{
		DirectLightSampling::LightCandidate Candidate;
		float2 ShapeSample;
		RestirReservoirCommon::ReservoirWeights Weights;
	};

	Reservoir EmptyReservoir()
	{
		Reservoir reservoir;
		reservoir.Candidate = DirectLightSampling::InvalidLightCandidate();
		reservoir.ShapeSample = 0.0f.xx;
		reservoir.Weights = (RestirReservoirCommon::ReservoirWeights)0;
		return reservoir;
	}

	bool IsValid(Reservoir reservoir)
	{
		const bool bCandidateValid = reservoir.Weights.Valid > 0.5f && DirectLightSampling::IsValid(reservoir.Candidate);
		const bool bPositiveWeights = reservoir.Weights.Sum > 0.0f && reservoir.Weights.Target > 0.0f;
		const bool bWeightedSamples = bPositiveWeights && reservoir.Weights.SampleCount > 0.0f;
		return bCandidateValid && bWeightedSamples;
	}

	float4 PackReservoirSample(Reservoir reservoir)
	{
		return IsValid(reservoir) ? float4((float)reservoir.Candidate.Light.Type, (float)reservoir.Candidate.Light.Index, reservoir.ShapeSample.x, reservoir.ShapeSample.y) : 0.0f.xxxx;
	}

	Reservoir UnpackReservoir(float4 samplePayload, float4 weightPayload)
	{
		Reservoir reservoir;
		reservoir.Candidate.Light.Type = (uint)(samplePayload.x + 0.5f);
		reservoir.Candidate.Light.Index = (uint)(samplePayload.y + 0.5f);
		reservoir.Candidate.SelectionPdf = 1.0f;
		reservoir.ShapeSample = saturate(samplePayload.zw);
		reservoir.Weights = RestirReservoirCommon::UnpackWeights(weightPayload);

		if (reservoir.Weights.SampleCount <= 0.0f)
		{
			return EmptyReservoir();
		}
		if (!IsValid(reservoir) || !DirectLightSampling::IsLightIdInRange(reservoir.Candidate.Light))
		{
			reservoir.Candidate = DirectLightSampling::InvalidLightCandidate();
			reservoir.ShapeSample = 0.0f.xx;
			RestirReservoirCommon::ClearSelectedWeight(reservoir.Weights);
		}

		return reservoir;
	}

	LightSampling::DirectLightSample ReplayLightSample(DirectLightSampling::LightCandidate candidate, float2 shapeSample, float3 positionWorld)
	{
		LightSampling::DirectLightSample sample = DirectLightSampling::SampleDirectLight(candidate, positionWorld, shapeSample);
		sample.LightSelectionPdf = 1.0f;
		return sample;
	}

	float GetFinalWeight(Reservoir reservoir)
	{
		return IsValid(reservoir) ? RestirReservoirCommon::NormalizeWeight(reservoir.Weights, MinPdf) : 0.0f;
	}
}

#endif
