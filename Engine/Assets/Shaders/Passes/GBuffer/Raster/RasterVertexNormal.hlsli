// The interpolated vertex normal of a rasterized pixel, by the same rule as at a ray hit.

#pragma once

#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Passes/GBuffer/Raster/GBufferVertexOutput.hlsli"

// Call it before a texture can discard the pixel: afterwards the derivatives are undefined on Vulkan.
float3 EvaluateRasterVertexNormal(GBufferVertexOutput input, float faceSign)
{
	// World space is left-handed and pixel rows run downward, so this cross product points toward the viewer.
	const float3 positionDx = ddx(input.PositionWorld);
	const float3 positionDy = ddy(input.PositionWorld);
	const float3 viewerSideNormal = cross(positionDx, positionDy);
	const float3 shadingNormal = normalize(input.NormalWorld);
	const float3 rasterVertexNormal = AlignToGeometricNormal(shadingNormal, viewerSideNormal * faceSign);
	return rasterVertexNormal;
}
