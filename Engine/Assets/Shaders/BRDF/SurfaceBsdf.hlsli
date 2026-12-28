// The glTF metallic-roughness surface BSDF with transmission: the value of each lobe.

#pragma once

#include "/Engine/BRDF/DielectricInterface.hlsli"
#include "/Engine/BRDF/Microfacet.hlsli"
#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"

namespace SurfaceBsdf
{
	struct Lobes
	{
		float3 Diffuse;
		float3 Specular;
		float3 Subsurface;
	};

	struct BxDFContext
	{
		float3 WorldPixelNormal;
		float3 WorldHalfVector;
		float NoL;
		float NoV;
		float VoH;
	};

	// RTXDI rejects light behind the triangle. The pixel normal defines the BSDF cosines for the remaining directions.
	bool TryBuildReflectionContext(float3 worldPixelNormal, float3 worldTriangleNormal, float3 worldViewDirection, float3 worldLightDirection, out BxDFContext context)
	{
		context = (BxDFContext) 0;
		const float NoL = dot(worldPixelNormal, worldLightDirection);
		const float NoV = dot(worldPixelNormal, worldViewDirection);
		const bool bThroughTriangle = dot(worldTriangleNormal, worldLightDirection) <= 0.0f;
		if (bThroughTriangle || NoL <= 0.0f || NoV <= 0.0f)
		{
			return false;
		}

		context.WorldPixelNormal = worldPixelNormal;
		context.WorldHalfVector = normalize(worldViewDirection + worldLightDirection);
		context.NoL = saturate(NoL);
		context.NoV = saturate(NoV);
		context.VoH = saturate(dot(worldViewDirection, context.WorldHalfVector));
		return true;
	}

	// Schlick's approximation with F90 = 1 (glTF 2.0 appendix B.3, Fresnel). The boundary of a solid takes the exact term,
	// because only that knows total internal reflection.
	float3 Fresnel(SurfaceMaterial material, float VoH)
	{
		const float3 F0 = material.SpecularF0();
		const float grazing = 1.0f - VoH;
		const float grazing2 = grazing * grazing;
		const float3 schlick = F0 + (1.0f - F0) * (grazing2 * grazing2 * grazing);
		const float3 fresnel = material.bRefractive ? lerp(DielectricInterface::Fresnel(VoH, material.RelativeIor).xxx, schlick, material.Metallic) : schlick;
		return fresnel;
	}

	// BSDF value of each lobe before the incident cosine. Diffuse and specular are the glTF 2.0 appendix B.3 model,
	// (1 - F) (1 - metallic) baseColor / pi + F D V. The subsurface lobe is wrap lighting (Green 2004, GPU Gems chapter
	// 16), a look and not a physical model: its albedo never exceeds the base colour, but it is not reciprocal.
	Lobes Evaluate(SurfaceMaterial material, BxDFContext context)
	{
		const float alpha = material.Roughness * material.Roughness;
		const float3 fresnel = Fresnel(material, context.VoH);
		const float3 diffuse = material.DiffuseAlbedo() * (1.0f - fresnel) * INV_PI;

		const float wrap = material.SubsurfaceStrength;
		const float wrappedCosine = saturate((context.NoL + wrap) / (1.0f + wrap));

		Lobes bsdf;
		bsdf.Diffuse = material.Opacity * diffuse * (1.0f - material.SubsurfaceStrength);
		const float distribution = Microfacet::Distribution(context.WorldPixelNormal, context.WorldHalfVector, alpha);
		const float visibility = Microfacet::Visibility(context.NoV, context.NoL, alpha);
		bsdf.Specular = material.Opacity * fresnel * (distribution * visibility);
		bsdf.Subsurface = material.Opacity * diffuse * material.SubsurfaceColor * (wrappedCosine * material.SubsurfaceStrength);
		return bsdf;
	}

	// Share of the light behind the surface that reaches the viewer in a straight line: all of it where the surface does
	// not cover (glTF 2.0 alphaMode BLEND, the "over" operator of Porter and Duff 1984), and elsewhere what crosses the
	// glass (glTF KHR_materials_transmission). A thin wall bends no light and, as in RTXPT, does not blur what is behind it.
	float3 StraightTransmittance(SurfaceMaterial material, float NoV)
	{
		const float3 throughGlass = (1.0f - Fresnel(material, NoV)) * material.SpecularTransmissionAlbedo();
		const float3 straightTransmittance = lerp(1.0f.xxx, throughGlass, material.Opacity);
		return straightTransmittance;
	}
}
