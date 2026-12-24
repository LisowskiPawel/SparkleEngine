#include "/Engine/RayTracing/RayTracingSceneTraceInline.hlsli"

Texture2D<float4> TemporalReservoirSampleTexture;
Texture2D<float4> TemporalReservoirWeightTexture;
RWTexture2D<float4> CurrentReservoirSampleTexture;
RWTexture2D<float4> CurrentReservoirWeightTexture;
RWTexture2D<float4> CurrentReservoirSurfaceTexture;
Texture2D SkyTexture;
SamplerState SamplerLinearNoMipWrapClampClamp;

#include "/Engine/Resources/FrameUniformData.hlsli"
#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"
#include "/Engine/Resources/MeshInstanceShaderData.hlsli"

RaytracingAccelerationStructure SceneTlas;

#include "/Engine/Passes/Lighting/Restir/Indirect/RestirIndirectReservoir.hlsli"

[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 extent;
	CurrentReservoirSampleTexture.GetDimensions(extent.x, extent.y);
	const uint2 pixelCoord = dispatchThreadId.xy;
	if (any(pixelCoord >= extent))
	{
		return;
	}

	const GBufferSurface surface = LoadGBufferSurface(pixelCoord);

	const float4 samplePayload = TemporalReservoirSampleTexture.Load(int3(pixelCoord, 0));
	const float4 weightPayload = TemporalReservoirWeightTexture.Load(int3(pixelCoord, 0));
	IndirectReservoir::Reservoir reservoir = IndirectReservoir::UnpackReservoir(samplePayload, weightPayload);

	if (surface.bValid && RestirIndirectSpatialReuse != 0u)
	{
		uint rng = RestirReservoirCommon::BuildSeed(pixelCoord, 0x5A71A1u);
		const uint offsetStart = uint(CommonRandom::Random01(rng) * 8.0f) & 7u;
		[unroll]
		for (uint sampleIndex = 0u; sampleIndex < RestirReservoirCommon::SpatialNeighborCount; ++sampleIndex)
		{
			int3 neighborTexel;
			if (!RestirReservoirCommon::FindSpatialNeighbor(pixelCoord, extent, surface, offsetStart, sampleIndex, neighborTexel))
			{
				continue;
			}

			const float4 neighborSample = TemporalReservoirSampleTexture.Load(neighborTexel);
			const float4 neighborWeight = TemporalReservoirWeightTexture.Load(neighborTexel);
			const IndirectReservoir::Reservoir neighbor = IndirectReservoir::UnpackReservoir(neighborSample, neighborWeight);
			const float selectionSample = CommonRandom::Random01(rng);
			IndirectReservoir::CombineReservoir(reservoir, neighbor, surface, RestirReservoirCommon::MaxSpatialM, selectionSample);
		}
	}

	CurrentReservoirSampleTexture[pixelCoord] = IndirectReservoir::PackSample(reservoir);
	CurrentReservoirWeightTexture[pixelCoord] = RestirReservoirCommon::PackWeights(reservoir.Weights);
	CurrentReservoirSurfaceTexture[pixelCoord] = RestirReservoirCommon::PackSurface(surface);
}
