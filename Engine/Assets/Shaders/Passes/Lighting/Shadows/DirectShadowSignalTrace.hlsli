// Traces the shadow ray of a pixel's chosen direct light sample and stores the share of the light that arrives.

#pragma once

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoir.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowTrace.hlsli"

RaytracingAccelerationStructure SceneTlas;
RWTexture2D<float4> ShadowVisibilitySignal;
Texture2D<float4> CurrentReservoirSample;
Texture2D<float4> CurrentReservoirWeight;

void TraceAndStoreDirectShadowSignal(uint2 pixelCoord)
{
	const float sceneDepth = LoadSceneDepth(pixelCoord);
	const RestirReservoir reservoir = RestirReservoirs::Load(CurrentReservoirSample, CurrentReservoirWeight, pixelCoord);
	float3 visibility = 1.0f.xxx;
	const bool bTraceShadow = !SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ) && RestirReservoirs::HasSample(reservoir);
	if (bTraceShadow)
	{
		const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
		const LightSampling::DirectLightSample lightSample = DirectLightSampling::EvaluatePackedSample(reservoir.PackedSample, positionWorld, false);

		const float2 encodedNormal = GBufferWorldVertexNormal.Load(int3(pixelCoord, 0)).zw;
		const float3 worldGeometricNormal = GBufferDirections::Decode(encodedNormal);
		const float positionError = GBufferPositionError(positionWorld, worldGeometricNormal);
		const float3 shadowOffset = worldGeometricNormal * positionError;
		visibility = TraceDirectLightVisibility(SceneTlas, positionWorld, shadowOffset, lightSample);
	}

	ShadowVisibilitySignal[pixelCoord] = float4(visibility, 1.0f);
}
