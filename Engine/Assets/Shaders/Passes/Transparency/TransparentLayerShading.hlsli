// The radiance one transparent surface adds to a pixel and the share of what lies behind it that it lets through.

#pragma once

#include "/Engine/Material/MaterialSurface.hlsli"
#include "/Engine/Passes/GBuffer/GBufferSurface.hlsli"
#include "/Engine/Passes/Lighting/PathTracing/PathLighting.hlsli"
#include "/Engine/Resources/FrameUniformData.hlsli"

struct TransparentLayerShading
{
	float3 Radiance;
	float3 Transmittance;
};

// Direct light, one path for everything indirect, and emission: the light an opaque pixel receives, without reuse.
TransparentLayerShading ShadeTransparentLayer(MaterialSurfaceSample surface, SurfaceFrame frame, float3 worldPosition, float worldPositionError, uint2 pixelCoord, uint gpuSceneSlot)
{
	if (surface.Material.Opacity == 0.0f)
	{
		const TransparentLayerShading uncovered = {0.0f.xxx, 1.0f.xxx};
		return uncovered;
	}

	const float3 worldRayOrigin = ComputeWorldPixelRayOrigin(pixelCoord);
	const float3 worldViewDirection = normalize(worldRayOrigin - worldPosition);
	PathSurface startingSurface = MakePathSurface(surface.Material, frame, worldPosition, worldPositionError, worldViewDirection);
	startingSurface.bBlendedOverBackground = true;

	const PathLighting::Seed seed = {pixelCoord, FrameIndex, gpuSceneSlot + 1u};
	const PathLighting::Result path = PathLighting::TraceSurfacePath(startingSurface, seed);
	const float3 directLighting = PathLighting::SampleDirectLighting(SceneTlas, startingSurface, seed, PathLighting::StartingSurface);

	const float NoV = saturate(dot(startingSurface.WorldPixelNormal, startingSurface.WorldViewDirection));

	TransparentLayerShading shading;
	shading.Radiance = surface.Material.Opacity * surface.Emissive + directLighting + path.DiffuseContribution + path.SpecularContribution;
	shading.Transmittance = SurfaceBsdf::StraightTransmittance(surface.Material, NoV);
	return shading;
}
