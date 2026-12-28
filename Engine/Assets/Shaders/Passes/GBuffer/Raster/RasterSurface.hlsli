// Evaluates the material and world-space frame at a rasterized sample.

#pragma once

#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/Passes/GBuffer/Raster/GBufferVertexOutput.hlsli"
#include "/Engine/Passes/GBuffer/Raster/RasterMaterial.hlsli"

SurfaceFrame EvaluateRasterSurface(GBufferVertexOutput input, bool bIsFrontFace, out MaterialSurfaceSample surface)
{
	// Derivatives must precede any alpha discard. With rows running downward this cross points at the viewer.
	const float3 positionDx = ddx(input.PositionWorld);
	const float3 positionDy = ddy(input.PositionWorld);
	const float3 viewerNormal = cross(positionDx, positionDy);
	const float faceSign = bIsFrontFace ? 1.0f : -1.0f;
	const float3 outwardNormal = dot(viewerNormal, viewerNormal) > 0.0f ? normalize(viewerNormal) * faceSign : SafeNormalize(input.WorldVertexNormal);

	const MaterialShaderData material = SceneMaterials[MaterialSlot];
	surface = RasterMaterial::Sample(material, input.TexCoord, input.Color);
	const SurfaceFrame frame = BuildSurfaceFrame(outwardNormal, input.WorldVertexNormal, input.WorldTangent, surface.NormalTangent, faceSign);
	return frame;
}
