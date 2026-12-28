// The surface point a light path scatters from.

#pragma once

#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"

struct PathSurface
{
	float3 WorldPosition;
	float WorldPositionError;
	float3 WorldTriangleNormal;
	float3 WorldPixelNormal;
	float3 WorldViewDirection;
	SurfaceMaterial Material;

	// Whether the image adds the light behind the surface itself, so the path must not carry it as well.
	bool bBlendedOverBackground;
};

PathSurface MakePathSurface(SurfaceMaterial material, SurfaceFrame frame, float3 worldPosition, float worldPositionError, float3 worldViewDirection)
{
	PathSurface surface = (PathSurface) 0;
	surface.Material = material;
	surface.WorldPosition = worldPosition;
	surface.WorldPositionError = worldPositionError;
	surface.WorldViewDirection = worldViewDirection;
	surface.WorldTriangleNormal = frame.WorldTriangleNormal;
	surface.WorldPixelNormal = FaceWorldPixelNormalToViewer(frame.WorldPixelNormal, worldViewDirection);
	return surface;
}
