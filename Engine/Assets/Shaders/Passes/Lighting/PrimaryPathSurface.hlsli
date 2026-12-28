// The surface a pixel sees, as the surface that light is sampled from.

#pragma once

#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"

PathSurface MakePathSurface(GBufferSurface surface)
{
	PathSurface pathSurface = (PathSurface) 0;
	pathSurface.WorldPosition = surface.WorldPosition;
	pathSurface.WorldPositionError = GBufferWorldPositionError(surface.WorldPosition, surface.WorldTriangleNormal);
	pathSurface.WorldTriangleNormal = surface.WorldTriangleNormal;
	pathSurface.WorldPixelNormal = surface.WorldPixelNormal;
	pathSurface.WorldViewDirection = surface.WorldViewDirection;
	pathSurface.Material = surface.Material;
	return pathSurface;
}
