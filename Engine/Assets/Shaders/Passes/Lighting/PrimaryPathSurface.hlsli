// The surface a pixel sees, as the surface that light is sampled from.

#pragma once

#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"

// The G-buffer keeps no geometric normal, so the shading normal stands for both.
PathSurface MakePathSurface(GBufferSurface surface)
{
	PathSurface pathSurface = (PathSurface) 0;
	pathSurface.PositionWorld = surface.PositionWorld;
	pathSurface.PositionError = GBufferPositionError(surface.PositionWorld, surface.NormalWorld);
	pathSurface.GeometricNormalWorld = surface.NormalWorld;
	pathSurface.NormalWorld = surface.NormalWorld;
	pathSurface.ViewDirectionWorld = surface.ViewDirectionWorld;
	pathSurface.Material = surface.Material;
	return pathSurface;
}
