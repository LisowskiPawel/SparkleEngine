// Walks the surfaces a ray passes in a straight line, from front to back.

#pragma once

#include "/Engine/BRDF/SurfaceBsdf.hlsli"
#include "/Engine/RayTracing/RayTracingInstanceMasks.hlsli"
#include "/Engine/RayTracing/RayTracingMaterialHit.hlsli"

namespace TransparentLayers
{
	static const uint MaximumCount = 32u;

	bool TakeNext(RaytracingAccelerationStructure sceneTlas, uint instanceMask, inout RayDesc ray, out RayTracingHitSurfaceData layer)
	{
		layer = (RayTracingHitSurfaceData) 0;
		if (ray.TMin >= ray.TMax)
		{
			return false;
		}

		const RayTracingTraceResult trace = TraceSceneRay(sceneTlas, ray, RAY_FLAG_CULL_BACK_FACING_TRIANGLES, instanceMask);
		if (trace.Hit == 0u || trace.RayT >= ray.TMax)
		{
			return false;
		}

		// Keep the line and its endpoint fixed. Resume one float past the hit so an inclusive TMin cannot repeat it.
		ray.TMin = asfloat(asuint(abs(trace.RayT)) + 1u);
		const bool bEvaluatePreviousPosition = false;
		layer = ReconstructRayTracingHitSurface(trace, bEvaluatePreviousPosition);
		return true;
	}

	// Straight shadows use the outside Fresnel term on both faces, as in NVIDIA's vk_gltf_renderer.
	float3 TraceTransmittance(RaytracingAccelerationStructure sceneTlas, RayDesc ray)
	{
		float3 transmittance = 1.0f.xxx;
		[loop]
		for (uint count = 0u; count < MaximumCount && any(transmittance > 0.0f); ++count)
		{
			RayTracingHitSurfaceData layer;
			const bool bFound = TakeNext(sceneTlas, RayTracingInstanceMaskTransmissive, ray, layer);
			if (!bFound)
			{
				break;
			}

			const float NoV = saturate(abs(dot(layer.Frame.WorldPixelNormal, ray.Direction)));
			transmittance *= SurfaceBsdf::StraightTransmittance(layer.Surface.Material, NoV);
		}

		return transmittance;
	}
}
