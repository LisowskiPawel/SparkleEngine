// Evaluates the material and world-space frame at a rasterized sample.

#pragma once

#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Passes/GBuffer/Raster/GBufferVertexOutput.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterMaterial.hlsli"

SurfaceFrame EvaluateRasterSurface(GBufferVertexOutput input, bool bIsFrontFace, out MaterialSurfaceSample surface)
{
	// Derivatives must precede any alpha discard. With rows running downward this cross points at the viewer.
	const float3 worldPositionDx = ddx(input.WorldPosition);
	const float3 worldPositionDy = ddy(input.WorldPosition);
	const float3 worldTriangleNormal = cross(worldPositionDx, worldPositionDy);
	const float faceSign = bIsFrontFace ? 1.0f : -1.0f;
	const bool bHasArea = dot(worldTriangleNormal, worldTriangleNormal) > 0.0f;
	const float3 outwardWorldTriangleNormal = bHasArea ? normalize(worldTriangleNormal) * faceSign : SafeNormalize(input.WorldVertexNormal);

	const MaterialShaderData material = SceneMaterials[MaterialSlot];
	surface = RasterMaterial::Sample(material, input.Uv, input.Color);
	const SurfaceFrame frame = BuildSurfaceFrame(outwardWorldTriangleNormal, input.WorldVertexNormal, input.WorldTangent, surface.TangentPixelNormal, faceSign);
	return frame;
}
