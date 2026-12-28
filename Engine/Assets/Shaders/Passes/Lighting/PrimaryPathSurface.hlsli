// The surface a pixel sees, as the surface that light is sampled from.

#pragma once

#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"

PathSurface MakePathSurface(GBufferSurface surface)
{
	PathSurface pathSurface = (PathSurface) 0;
	pathSurface.PositionWorld = surface.PositionWorld;
	pathSurface.PositionError = GBufferPositionError(surface.PositionWorld, surface.WorldGeometricNormal);
	pathSurface.WorldGeometricNormal = surface.WorldGeometricNormal;
	pathSurface.WorldPixelNormal = surface.WorldPixelNormal;
	pathSurface.ViewDirectionWorld = surface.ViewDirectionWorld;
	pathSurface.Material = surface.Material;
	return pathSurface;
}
