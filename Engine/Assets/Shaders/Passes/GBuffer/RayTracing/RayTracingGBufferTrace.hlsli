// Traces the primary ray of a pixel and stores the surface it finds, or the sky, in the G-buffer.

#pragma once

#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Passes/GBuffer/GBufferPacking.hlsli"
#include "/Engine/Passes/GBuffer/MotionVector.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialHit.hlsli"

RWTexture2D<float4> GBufferBaseColor;
RWTexture2D<float4> GBufferWorldNormal;
RWTexture2D<float4> GBufferWorldTangent;
RWTexture2D<float4> GBufferMaterial;
RWTexture2D<float4> GBufferEmissive;
RWTexture2D<float4> GBufferSubsurface;
RWTexture2D<float> GBufferDeviceZ;
RWTexture2D<float2> GBufferMotionVector;
RWTexture2D<uint> GBufferInstanceIdentity;
RaytracingAccelerationStructure SceneTlas;

void TraceAndStoreGBuffer(uint2 pixelCoord)
{
	const RayDesc ray = ComputePixelRay(pixelCoord);
	const RayTracingTraceResult trace = TraceSceneRay(SceneTlas, ray, RAY_FLAG_CULL_BACK_FACING_TRIANGLES, RayTracingInstanceMaskOpaque | RayTracingInstanceMaskSolidGlass);

	GBufferPixel pixel = GBufferPacking::EncodeSky();
	float deviceZ = 0.0f;
	const bool bHasHit = trace.Hit != 0u;
	if (bHasHit)
	{
		const bool bEvaluatePreviousPosition = true;
		const RayTracingHitSurfaceData hit = ReconstructRayTracingHitSurface(trace, bEvaluatePreviousPosition);

		const float4 positionClip = mul(float4(hit.PositionWorld, 1.0f), ViewProjMTX);
		const float4 previousClipPosition = mul(float4(hit.PreviousPositionWorld, 1.0f), PreviousWorldToClipMatrix);
		const float2 motionVector = MotionVectors::Compute(float2(pixelCoord) + 0.5f, previousClipPosition);

		pixel = GBufferPacking::EncodeSurface(hit.Surface, hit.NormalWorld, hit.TangentWorld, motionVector, hit.GpuSceneSlot);
		deviceZ = positionClip.z / max(positionClip.w, 1.0e-6f);
	}

	GBufferBaseColor[pixelCoord] = pixel.BaseColor;
	GBufferWorldNormal[pixelCoord] = pixel.WorldNormal;
	GBufferWorldTangent[pixelCoord] = pixel.WorldTangent;
	GBufferMaterial[pixelCoord] = pixel.Material;
	GBufferEmissive[pixelCoord] = pixel.Emissive;
	GBufferSubsurface[pixelCoord] = pixel.Subsurface;
	GBufferDeviceZ[pixelCoord] = deviceZ;
	GBufferMotionVector[pixelCoord] = pixel.MotionVector;
	GBufferInstanceIdentity[pixelCoord] = pixel.InstanceIdentity;
}
