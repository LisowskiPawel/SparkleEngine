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
	SolidTransport::Segment TakeNext(RaytracingAccelerationStructure sceneTlas, uint instanceMask, inout RayDesc ray, inout InteriorList interior)
	{
		const SolidTransport::Segment layer = SolidTransport::TraceSegment(sceneTlas, ray, instanceMask, interior);
		if (layer.bFound)
		{
			const float remainingDistance = ray.TMax - layer.Distance;
			ray = RayEndpoints::Continuation(layer.Hit.PositionWorld, layer.Hit.GeometricNormalWorld, layer.Hit.PositionError, ray.Direction);
			ray.TMax = remainingDistance;
			interior = layer.InteriorBehind;
		}
		return layer;
	}

	// Share of the light at the far end of the ray that passes every transmissive surface on it, solids included (the shadow
	// rays of NVIDIA's vk_gltf_renderer). Tint and absorption colour it. A solid also bends light and gathers it into
	// caustics, which a straight ray cannot find.
	float3 TraceTransmittance(RaytracingAccelerationStructure sceneTlas, RayDesc ray, InteriorList interior)
	{
		float3 transmittance = 1.0f.xxx;
		[loop]
		for (uint count = 0u; count < MaximumCount; ++count)
		{
			const SolidTransport::Segment layer = TakeNext(sceneTlas, RayTracingInstanceMaskTransmissive, ray, interior);
			transmittance *= layer.Transmittance;
			if (!layer.bFound || !any(transmittance > 0.0f))
			{
				break;
			}

			// The straight line leaves a solid at the angle it had in air. By symmetry both crossings reflect the same share
			// of light there, so each takes the index as seen from outside.
			SurfaceMaterial material = layer.Hit.Surface.Material;
			material.Eta = min(material.Eta, rcp(material.Eta));
			const float NoV = saturate(-dot(layer.NormalWorld, ray.Direction));
			transmittance *= SurfaceBsdf::StraightTransmittance(material, NoV);
		}
		return transmittance;
	}
}
