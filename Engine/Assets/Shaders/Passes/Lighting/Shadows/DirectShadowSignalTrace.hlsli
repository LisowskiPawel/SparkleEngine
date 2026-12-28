// Traces the shadow ray of a pixel's chosen direct light sample and stores the share of the light that arrives.

#pragma once

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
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
	if (!SceneDepthEncoding::IsSkyDepth(sceneDepth, FarZ) && RestirReservoirs::HasSample(reservoir))
	{
		const float3 positionWorld = ReconstructGBufferWorldPosition(pixelCoord, sceneDepth);
		const LightSampling::DirectLightSample lightSample = DirectLightSampling::EvaluatePackedSample(reservoir.PackedSample, positionWorld, false);
		const float3 viewDirectionWorld = normalize(ComputePixelRayOriginWorld(pixelCoord) - positionWorld);
		const float3 normalWorld = FaceShadingNormalToViewer(LoadGBufferNormal(pixelCoord), viewDirectionWorld);
		const float3 litSideNormalWorld = SurfaceLighting::LitSideNormal(normalWorld, normalWorld, lightSample.DirectionWorld);
		const float3 shadowOffset = litSideNormalWorld * GBufferPositionError(positionWorld, normalWorld);
		const InteriorList inAir = (InteriorList) 0;
		visibility = TraceDirectLightVisibility(SceneTlas, positionWorld, shadowOffset, lightSample, inAir);
	}
	ShadowVisibilitySignal[pixelCoord] = float4(visibility, 1.0f);
}
