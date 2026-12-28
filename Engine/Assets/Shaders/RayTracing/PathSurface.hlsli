// The surface point a light path scatters from.

#pragma once

#include "/Engine/Material/SurfaceMaterial.hlsli"
#include "/Engine/RayTracing/RayMedium.hlsli"

struct PathSurface
{
	float3 PositionWorld;
	float PositionError;
	float3 GeometricNormalWorld;
	float3 NormalWorld;
	float3 ViewDirectionWorld;
	SurfaceMaterial Material;

	// RTXPT PathTracerNestedDielectrics.hlsli updates the medium on transmission.
	// Keep both sides here until the scattering direction is known.
	RayMedium IncidentMedium;
	RayMedium TransmittedMedium;

	// Whether the image adds the light behind the surface itself, so the path must not carry it as well.
	bool bBlendedOverBackground;

	RayMedium MediumForDirection(float3 directionWorld)
	{
		const bool bCrossesSurface = dot(directionWorld, GeometricNormalWorld) < 0.0f;
		if (bCrossesSurface)
		{
			return TransmittedMedium;
		}

		return IncidentMedium;
	}
};
