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
TransparentLayerShading ShadeTransparentLayer(MaterialSurfaceSample surface, float3 normalWorld, float3 positionWorld, uint2 pixelCoord, uint gpuSceneSlot)
{
	const float3 rayOriginWorld = ComputePixelRayOriginWorld(pixelCoord);
	const GBufferSurface layer = BuildGBufferSurface(surface.Material, normalWorld, positionWorld, rayOriginWorld);
	PathSurface startingSurface = PathLighting::MakeStartingSurface(layer);
	startingSurface.bBlendedOverBackground = true;

	const PathLighting::Seed seed = {pixelCoord, FrameIndex, gpuSceneSlot + 1u};
	const PathLighting::Result path = PathLighting::TraceSurfacePath(startingSurface, seed);
	const float3 directLighting = PathLighting::SampleDirectLighting(SceneTlas, startingSurface, seed, PathLighting::StartingSurface);
	const float normalDotView = dot(layer.NormalWorld, layer.ViewDirectionWorld);
	const float NoV = saturate(normalDotView);

	TransparentLayerShading shading;
	shading.Radiance = surface.Material.Opacity * surface.Emissive + directLighting + path.DiffuseContribution + path.SpecularContribution;
	shading.Transmittance = SurfaceBsdf::StraightTransmittance(surface.Material, NoV);
	return shading;
}
