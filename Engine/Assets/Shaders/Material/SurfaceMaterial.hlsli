#pragma once

// Evaluated material parameters shared by the GBuffer, ray hits, direct lighting and path sampling.
struct SurfaceMaterial
{
	float3 BaseColor;
	float Roughness;
	float Metallic;
	float DielectricF0;
	float3 SubsurfaceColor;
	float SubsurfaceStrength;

	float3 SpecularF0() { return lerp(DielectricF0.xxx, BaseColor, Metallic); }

	float3 DiffuseAlbedo() { return BaseColor * (1.0f - Metallic); }
};
