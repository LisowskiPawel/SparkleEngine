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
		// Reflected on the side the light comes from, or scattered through a thin surface to its other side.
		float3 Diffuse;
		float3 Specular;
		float3 Subsurface;
	};

	struct BxDFContext
	{
		float3 Normal;
		float3 HalfVector;
		float NoL;
		float NoV;
		float VoH;
	};

	// All directions are unit length and point away from the surface.
	BxDFContext BuildContext(float3 normal, float3 viewDirection, float3 lightDirection)
	{
		BxDFContext context;
		context.Normal = normal;
		context.HalfVector = normalize(viewDirection + lightDirection);
		context.NoL = saturate(dot(normal, lightDirection));
		context.NoV = saturate(dot(normal, viewDirection));
		context.VoH = saturate(dot(viewDirection, context.HalfVector));
		return context;
	}

	// Schlick's approximation with F90 = 1 (glTF 2.0 appendix B.3, Fresnel). The boundary of a solid takes the exact term,
	// because only that knows total internal reflection.
	float3 Fresnel(SurfaceMaterial material, float VoH)
	{
		const float3 F0 = material.SpecularF0();
		const float grazing = 1.0f - VoH;
		const float grazing2 = grazing * grazing;
		const float3 schlick = F0 + (1.0f - F0) * (grazing2 * grazing2 * grazing);
		return material.bRefractive ? lerp(DielectricInterface::Fresnel(VoH, material.Eta).xxx, schlick, material.Metallic) : schlick;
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
		bsdf.Specular = material.Opacity * fresnel * (Microfacet::Distribution(context.Normal, context.HalfVector, alpha) * Microfacet::Visibility(context.NoV, context.NoL, alpha));
		bsdf.Subsurface = material.Opacity * diffuse * material.SubsurfaceColor * (wrappedCosine * material.SubsurfaceStrength);
		return bsdf;
	}

	// BSDF value for light from behind a thin surface, before the incident cosine: a Lambertian lobe about the opposite
	// normal (glTF KHR_materials_diffuse_transmission). What the interface toward the viewer reflects does not pass it,
	// so Fresnel takes the view angle, as in NVIDIA's nvpro_core2, bsdf_functions.h.
	float3 EvaluateDiffuseTransmission(SurfaceMaterial material, float NoV)
	{
		const float3 entering = 1.0f - Fresnel(material, NoV);
		return material.Opacity * material.DiffuseTransmissionAlbedo() * entering * INV_PI;
	}

	// Share of the light behind the surface that reaches the viewer in a straight line: all of it where the surface does
	// not cover (glTF 2.0 alphaMode BLEND, the "over" operator of Porter and Duff 1984), and elsewhere what crosses the
	// glass (glTF KHR_materials_transmission). A thin wall bends no light and, as in RTXPT, does not blur what is behind it.
	float3 StraightTransmittance(SurfaceMaterial material, float NoV)
	{
		const float3 throughGlass = (1.0f - Fresnel(material, NoV)) * material.SpecularTransmissionAlbedo();
		return lerp(1.0f.xxx, throughGlass, material.Opacity);
	}
}
