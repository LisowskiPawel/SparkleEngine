#pragma once

#include "/Engine/Lighting/PackedLightSample.hlsli"
#include "/Engine/Passes/Lighting/Restir/RestirReservoirCommon.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowTrace.hlsli"

RaytracingAccelerationStructure SceneTlas;
RWTexture2D<float> ShadowVisibilitySignal;
Texture2D<float4> CurrentReservoirSample;
Texture2D<float4> CurrentReservoirWeight;

void TraceAndStoreDirectShadowSignal(uint2 pixelCoord)
{
	const float sceneDepth = LoadSceneDepth(pixelCoord);
	const RestirReservoir reservoir = RestirReservoirs::Load(CurrentReservoirSample, CurrentReservoirWeight, pixelCoord);
	float visibility = 1.0f;
	if (!SceneDepthUtils::IsSkyDepth(sceneDepth, FarZ) && RestirReservoirs::HasSample(reservoir))
	{
		const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
		const LightSampling::DirectLightSample lightSample = PackedLightSample::Evaluate(reservoir.PackedSample, positionWorld);
		visibility = TraceDirectLightVisibility(SceneTlas, positionWorld, LoadGBufferNormal(pixelCoord), lightSample);
	}
	ShadowVisibilitySignal[pixelCoord] = visibility;
}
