#include "/Engine/Resources/ViewTemporalUniformData.hlsli"

#include "/Engine/Passes/Lighting/Direct/DirectLightReservoir.hlsli"

RWTexture2D<float4> TemporalReservoirSample;
RWTexture2D<float4> TemporalReservoirWeight;
Texture2D<float4> PreviousReservoirSample;
Texture2D<float4> PreviousReservoirWeight;
Texture2D<float4> PreviousReservoirSurface;
Texture2D GBufferMotionVector;

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 extent;
	TemporalReservoirSample.GetDimensions(extent.x, extent.y);

	const uint2 pixelCoord = dispatchThreadId.xy;
	if (any(pixelCoord >= extent))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	DirectReservoir::Reservoir reservoir = DirectReservoir::BuildInitialReservoir(surface, pixelCoord);

	if (surface.bValid && HistoryValid != 0u)
	{
		int3 historyTexel;
		if (RestirReservoirCommon::FindTemporalHistory(pixelCoord, extent, surface, GBufferMotionVector, PreviousReservoirSurface, historyTexel))
		{
			const float4 historySample = PreviousReservoirSample.Load(historyTexel);
			const float4 historyWeight = PreviousReservoirWeight.Load(historyTexel);
			const DirectReservoir::Reservoir previous = DirectReservoir::UnpackReservoir(historySample, historyWeight);

			uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x7151u);
			const float selectionSample = CommonRandom::Random01(rng);
			DirectReservoir::CombineReservoir(reservoir, previous, surface, RestirReservoirCommon::MaxTemporalM, selectionSample);
		}
	}

	TemporalReservoirSample[pixelCoord] = DirectReservoir::PackReservoirSample(reservoir);
	TemporalReservoirWeight[pixelCoord] = RestirReservoirCommon::PackWeights(reservoir.Weights);
}
