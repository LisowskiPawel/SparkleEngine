#ifndef SPARKLE_RAY_TRACING_GBUFFER_COMMON_HLSLI
#define SPARKLE_RAY_TRACING_GBUFFER_COMMON_HLSLI

#include "/Engine/Resources/ViewUniformData.hlsli"
#include "/Engine/Resources/ViewCameraUniformData.hlsli"
#include "/Engine/Resources/ViewTemporalUniformData.hlsli"

#include "/Engine/Geometry/ScreenSpace.hlsli"
#include "/Engine/Geometry/Transforms.hlsli"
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

namespace RayTracingGBuffer
{
	static const uint CullFlags = RAY_FLAG_CULL_BACK_FACING_TRIANGLES;
	static const uint InstanceMask = 0xFFu;
	static const float MinimumT = 0.001f;

	float ComputeDeviceZ(float3 positionWorld)
	{
		const float4 positionClip = PositionWorldToClip(float4(positionWorld, 1.0f));
		return positionClip.z / max(positionClip.w, 1.0e-6f);
	}

	float2 ComputeMotionVector(RayTracingHitSurfaceData surface)
	{
		const float4 currentClipPosition = PositionWorldToClip(float4(surface.PositionWorld, 1.0f));
		const float4 previousClipPosition = mul(float4(surface.PreviousPositionWorld, 1.0f), PreviousWorldToClipMatrix);
		return MotionVectors::Compute(currentClipPosition, previousClipPosition, ViewportSize);
	}

	void StoreMiss(uint2 pixelCoord)
	{
		GBufferBaseColor[pixelCoord] = GBufferPacking::SkyBaseColor;
		GBufferWorldNormal[pixelCoord] = GBufferPacking::SkyWorldNormal;
		GBufferWorldTangent[pixelCoord] = 0.0f.xxxx;
		GBufferMaterial[pixelCoord] = GBufferPacking::SkyMaterial;
		GBufferEmissive[pixelCoord] = 0.0f.xxxx;
		GBufferSubsurface[pixelCoord] = 0.0f.xxxx;
		GBufferDeviceZ[pixelCoord] = 0.0f;
		GBufferMotionVector[pixelCoord] = 0.0f.xx;
		GBufferInstanceIdentity[pixelCoord] = 0u;
	}

	void StoreHit(uint2 pixelCoord, RayTracingHitSurfaceData surface)
	{
		GBufferBaseColor[pixelCoord] = GBufferPacking::PackBaseColor(surface.BaseColor, surface.Alpha, surface.AlphaMode);
		GBufferWorldNormal[pixelCoord] = GBufferPacking::PackWorldNormal(surface.NormalWorld);
		GBufferWorldTangent[pixelCoord] = GBufferPacking::PackWorldTangent(surface.TangentWorld);
		GBufferMaterial[pixelCoord] = GBufferPacking::PackMaterial(surface.Metallic, surface.Roughness, surface.AmbientOcclusion, surface.DielectricF0);
		GBufferEmissive[pixelCoord] = GBufferPacking::PackEmissive(surface.EmissiveColor);
		GBufferSubsurface[pixelCoord] = GBufferPacking::PackSubsurface(surface.SubsurfaceColor, surface.SubsurfaceStrength);
		GBufferDeviceZ[pixelCoord] = ComputeDeviceZ(surface.PositionWorld);
		GBufferMotionVector[pixelCoord] = ComputeMotionVector(surface);
		GBufferInstanceIdentity[pixelCoord] = GBufferWriteInstanceIdentity != 0u ? surface.GpuSceneSlot + 1u : 0u;
	}

	void TraceAndStore(uint2 pixelCoord)
	{
		const RayDesc ray = {Position, MinimumT, ComputeSkyViewDirectionWorld(pixelCoord), FarZ};
		const RayTracingTraceResult trace = TraceSceneRay(SceneTlas, ray, CullFlags, InstanceMask);
		const bool bEvaluatePreviousPosition = true;
		const RayTracingHitSurfaceData surface = ReconstructRayTracingHitSurface(trace, bEvaluatePreviousPosition);
		if (!surface.bValid)
		{
			StoreMiss(pixelCoord);
			return;
		}

		StoreHit(pixelCoord, surface);
	}

}

#endif
