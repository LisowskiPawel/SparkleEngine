#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"
#include "/Engine/Resources/ViewTemporalUniformData.hlsli"
#include "/Engine/Resources/ViewUniformData.hlsli"

RWTexture2D<float4> TemporalReservoirSampleTexture;
RWTexture2D<float4> TemporalReservoirWeightTexture;
Texture2D<float4> PreviousReservoirSampleTexture;
Texture2D<float4> PreviousReservoirWeightTexture;
Texture2D<float4> PreviousReservoirSurfaceTexture;
Texture2D GBufferMotionVector;
Texture2D SkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;

#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"
#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

RaytracingAccelerationStructure SceneTlas;

#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 extent;
	TemporalReservoirSampleTexture.GetDimensions(extent.x, extent.y);
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (any(pixelCoord >= extent))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);
	IndirectReservoir::Reservoir reservoir = IndirectReservoir::BuildInitialReservoir(surface, pixelCoord);

	const bool bReuseHistory = RestirIndirectTemporalReuse != 0u && HistoryValid != 0u;
	if (surface.bValid && bReuseHistory)
	{
		int3 historyTexel;
		if (RestirReservoirCommon::FindTemporalHistory(pixelCoord, extent, surface, GBufferMotionVector, PreviousReservoirSurfaceTexture, historyTexel))
		{
			const float4 historySample = PreviousReservoirSampleTexture.Load(historyTexel);
			const float4 historyWeight = PreviousReservoirWeightTexture.Load(historyTexel);
			const IndirectReservoir::Reservoir previous = IndirectReservoir::UnpackReservoir(historySample, historyWeight);

			uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x7E4F0A1u);
			const float selectionSample = CommonRandom::Random01(rng);
			IndirectReservoir::CombineReservoir(reservoir, previous, surface, RestirReservoirCommon::MaxTemporalM, selectionSample);
		}
	}

	TemporalReservoirSampleTexture[pixelCoord] = IndirectReservoir::PackSample(reservoir);
	TemporalReservoirWeightTexture[pixelCoord] = RestirReservoirCommon::PackWeights(reservoir.Weights);
}
