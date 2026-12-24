#ifndef SPARKLE_DIRECT_SHADOW_SIGNAL_COMMON_HLSLI
#define SPARKLE_DIRECT_SHADOW_SIGNAL_COMMON_HLSLI

#include "/Engine/Resources/ViewCameraUniformData.hlsli"

#include "/Engine/Passes/Lighting/Direct/DirectLightReservoirData.hlsli"
#include "/Engine/Passes/GBuffer/GBufferUtils.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowSignalPacking.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowTrace.hlsli"

RaytracingAccelerationStructure SceneTlas;

RWTexture2D<float4> ShadowVisibilitySignal;
Texture2D<float4> CurrentReservoirSample;
Texture2D<float4> CurrentReservoirWeight;

ShadowVisibilitySample EvaluateDirectShadowSignal(uint2 pixelCoord)
{
	const float sceneDepth = LoadSceneDepth(pixelCoord);
	if (IsSkyPixel(sceneDepth))
	{
		return BuildShadowSignal(false, 0.0f, 0.0f);
	}

	const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
	const float3 packedNormal = GBufferWorldNormal.Load(int3(pixelCoord, 0)).xyz;
	const float3 normalWorld = SafeNormalize(packedNormal);
	const float4 samplePayload = CurrentReservoirSample.Load(int3(pixelCoord, 0));
	const float4 weightPayload = CurrentReservoirWeight.Load(int3(pixelCoord, 0));
	const DirectReservoir::Reservoir reservoir = DirectReservoir::UnpackReservoir(samplePayload, weightPayload);
	if (!DirectReservoir::HasSelectedLight(reservoir))
	{
		return BuildShadowSignal(false, 0.0f, 0.0f);
	}

	const LightSampling::DirectLightSample lightSample = DirectLightSampling::SampleDirectLight(reservoir.Light, positionWorld, reservoir.ShapeSample);
	const bool bCastsShadow = DirectLightSampling::CastsShadow(reservoir.Light);
	return TraceDirectLightSample(SceneTlas, positionWorld, normalWorld, lightSample, bCastsShadow);
}

void TraceAndStoreDirectShadowSignal(uint2 pixelCoord)
{
	uint2 extent;
	ShadowVisibilitySignal.GetDimensions(extent.x, extent.y);
	if (any(pixelCoord >= extent))
	{
		return;
	}

	const ShadowVisibilitySample signal = EvaluateDirectShadowSignal(pixelCoord);
	ShadowVisibilitySignal[pixelCoord] = PackShadowSignal(signal);
}

#endif
