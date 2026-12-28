// The surface point a light path scatters from.

#pragma once

#include "/Engine/Material/SurfaceMaterial.hlsli"

struct PathSurface
{
	float3 PositionWorld;
	float PositionError;
	float3 WorldGeometricNormal;
	float3 WorldPixelNormal;
	float3 ViewDirectionWorld;
	SurfaceMaterial Material;

	// Whether the image adds the light behind the surface itself, so the path must not carry it as well.
	bool bBlendedOverBackground;
};
