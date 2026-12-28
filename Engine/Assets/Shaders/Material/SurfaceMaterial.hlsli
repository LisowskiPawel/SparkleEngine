// The evaluated material of a surface point, shared by the G-buffer, ray hits, direct lighting and path sampling.

#pragma once

#include "/Engine/BRDF/DielectricInterface.hlsli"

struct SurfaceMaterial
{
	float3 BaseColor;
	// Share of the pixel or ray the surface covers (glTF 2.0, alphaMode BLEND). One on every other material.
	float Opacity;
	float Roughness;
	float Metallic;
	float DielectricF0;

	float3 SubsurfaceColor;
	float SubsurfaceStrength;

	// Transmission factor multiplied by the transmission texture red channel.
	float Transmission;
	bool bRefractive;
	// Incident IOR divided by transmitted IOR at this surface.
	float RelativeIor;

	// Epic's Path Tracer, Basic Glass Material, derives IOR from specular reflectance.
	// The camera starts in air. A ray crossing between solids supplies its own ratio.
	void SetDielectricF0(float f0)
	{
		DielectricF0 = f0;
		const float materialIor = DielectricInterface::IndexOfRefraction(DielectricF0);
		RelativeIor = rcp(materialIor);
	}

	float3 SpecularF0()
	{
		const float3 specularF0 = lerp(DielectricF0.xxx, BaseColor, Metallic);
		return specularF0;
	}

	float3 DiffuseAlbedo()
	{
		const float3 diffuseAlbedo = BaseColor * ((1.0f - Metallic) * (1.0f - Transmission));
		return diffuseAlbedo;
	}

	// Light crosses the boundary of a solid twice, on its way in and out, so each crossing takes the root of the tint
	// (RTXPT, BxDF.hlsli, FalcorBSDF).
	float3 SpecularTransmissionAlbedo()
	{
		const float3 tint = bRefractive ? sqrt(BaseColor) : BaseColor;
		const float3 specularTransmissionAlbedo = tint * (Transmission * (1.0f - Metallic));
		return specularTransmissionAlbedo;
	}
};
