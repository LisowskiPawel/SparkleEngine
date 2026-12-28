// The surface a pixel sees, as the surface that light is sampled from.

#pragma once

#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"

// The G-buffer keeps no geometric normal, so the shading normal stands for both.
PathSurface MakePathSurface(GBufferSurface surface)
{
	PathSurface pathSurface = (PathSurface) 0;
	pathSurface.PositionWorld = surface.PositionWorld;
	pathSurface.GeometricNormalWorld = surface.NormalWorld;
	pathSurface.NormalWorld = surface.NormalWorld;
	pathSurface.ViewDirectionWorld = surface.ViewDirectionWorld;
	pathSurface.Material = surface.Material;

	pathSurface.IncidentMedium = Air;
	pathSurface.TransmittedMedium = Air;
	return pathSurface;
}

namespace PathLighting
{
	// The viewer stands in air.
	PathSurface MakeStartingSurface(GBufferSurface primarySurface)
	{
		PathSurface surface = MakePathSurface(primarySurface);
		// Use the same position bound for camera hits and transparent layers.
		surface.PositionError = GBufferPositionError(primarySurface.PositionWorld, primarySurface.NormalWorld);

		if (surface.Material.bRefractive)
		{
			surface.TransmittedMedium.Enter(primarySurface.MaterialSlot);
			const float transmittedIor = surface.TransmittedMedium.IndexOfRefraction();
			surface.Material.RelativeIor = rcp(transmittedIor);
		}

		return surface;
	}
}
