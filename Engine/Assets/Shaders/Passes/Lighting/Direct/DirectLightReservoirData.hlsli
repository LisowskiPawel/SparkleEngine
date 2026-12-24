#ifndef SPARKLE_DIRECT_LIGHT_RESERVOIR_DATA_HLSLI
#define SPARKLE_DIRECT_LIGHT_RESERVOIR_DATA_HLSLI

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoirCommon.hlsli"

namespace DirectReservoir
{
	static const float MinPdf = 1.0e-6f;

	struct Reservoir
	{
		DirectLightSampling::LightId Light;
		float2 ShapeSample;
		RestirReservoirCommon::ReservoirWeights Weights;
	};

	bool HasSelectedLight(Reservoir reservoir)
	{
		return reservoir.Weights.Valid > 0.5f;
	}

	float4 PackReservoirSample(Reservoir reservoir)
	{
		return HasSelectedLight(reservoir) ? float4((float) reservoir.Light.Type, (float) reservoir.Light.Index, reservoir.ShapeSample.x, reservoir.ShapeSample.y) : 0.0f.xxxx;
	}

	Reservoir UnpackReservoir(float4 samplePayload, float4 weightPayload)
	{
		Reservoir reservoir;
		reservoir.Light.Type = (uint) (samplePayload.x + 0.5f);
		reservoir.Light.Index = (uint) (samplePayload.y + 0.5f);
		reservoir.ShapeSample = saturate(samplePayload.zw);
		reservoir.Weights = RestirReservoirCommon::UnpackWeights(weightPayload);

		if (reservoir.Weights.SampleCount <= 0.0f)
		{
			return (Reservoir) 0;
		}
		const bool bPositiveWeights = reservoir.Weights.Sum > 0.0f && reservoir.Weights.Target > 0.0f;
		const bool bSelected = HasSelectedLight(reservoir) && bPositiveWeights;
		if (!bSelected || !DirectLightSampling::IsLightIdInRange(reservoir.Light))
		{
			RestirReservoirCommon::ClearSelectedWeight(reservoir.Weights);
		}

		return reservoir;
	}

}

#endif
