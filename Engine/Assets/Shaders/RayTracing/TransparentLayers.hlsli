// Walks the surfaces a ray passes in a straight line, from front to back.

#pragma once

#include "/Engine/BRDF/SurfaceBsdf.hlsli"
#include "/Engine/RayTracing/RayTracingInstanceMasks.hlsli"
#include "/Engine/RayTracing/SolidTransport.hlsli"

namespace TransparentLayers
{
	// More surfaces than a ray crosses in a row of drinking glasses, where each takes four. It bounds the loops: what
	// lies behind the last one is seen as if nothing transparent were left.
	static const uint MaximumCount = 32u;

	// Finds the next surface along the ray, then moves the ray and its solids past it.
	SolidTransport::Segment TakeNext(RaytracingAccelerationStructure sceneTlas, uint instanceMask, inout RayDesc ray, inout RayMedium medium)
	{
		const SolidTransport::Segment layer = SolidTransport::TraceSegment(sceneTlas, ray, instanceMask, medium);
		if (layer.bFound)
		{
			SolidTransport::AdvancePastHit(ray, layer.Hit, layer.Distance);
			medium = layer.TransmittedMedium;
		}

		return layer;
	}

	float3 ShadowTransmittance(SolidTransport::Segment layer, float3 directionWorld)
	{
		// Straight shadows approximate refraction (nvpro-samples/vk_gltf_renderer 7d31471ad8, getShadowTransmission).
		// Sparkle uses the lower-to-higher IOR ratio on both faces to avoid artificial total internal reflection.
		SurfaceMaterial material = layer.Hit.Surface.Material;
		const float inverseRelativeIor = rcp(material.RelativeIor);
		material.RelativeIor = min(material.RelativeIor, inverseRelativeIor);
		const float NoV = saturate(-dot(layer.NormalWorld, directionWorld));
		const float3 shadowTransmittance = SurfaceBsdf::StraightTransmittance(material, NoV);
		return shadowTransmittance;
	}

	// Share of the light at the far end of the ray that passes every transmissive surface on it, solids included (the shadow
	// rays of NVIDIA's vk_gltf_renderer). Surface tint colours it. A solid also bends light and gathers it into
	// caustics, which a straight ray cannot find.
	float3 TraceTransmittance(RaytracingAccelerationStructure sceneTlas, RayDesc ray, RayMedium medium)
	{
		float3 transmittance = 1.0f.xxx;
		[loop]
		for (uint count = 0u; count < MaximumCount; ++count)
		{
			const SolidTransport::Segment layer = TakeNext(sceneTlas, RayTracingInstanceMaskTransmissive, ray, medium);
			const bool bStopTraversal = !layer.bFound || !any(transmittance > 0.0f);
			if (bStopTraversal)
			{
				break;
			}

			transmittance *= ShadowTransmittance(layer, ray.Direction);
		}

		return transmittance;
	}
}
