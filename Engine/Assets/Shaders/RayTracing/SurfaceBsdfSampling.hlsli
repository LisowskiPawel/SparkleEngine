// Importance samples the surface BSDF for path tracing.

#pragma once

#include "/Engine/BRDF/SurfaceBsdf.hlsli"
#include "/Engine/Common/Color.hlsli"
#include "/Engine/Common/Sampling.hlsli"
#include "/Engine/Geometry/TangentFrame.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"

namespace SurfaceBsdf
{
	struct DirectionSample
	{
		float3 DirectionWorld;
		// Lobe value times the incident cosine over the density of the direction. Zero where the BSDF has no support.
		float3 DiffuseThroughput;
		float3 SpecularThroughput;
		// Whether the specular lobe drew the direction. The density of the other lobe weighs it either way.
		bool bSpecularLobe;
		// Density over solid angle of the direction. Zero for a mirror, straight transmission and refraction, whose light no
		// light sample carries.
		float PdfW;
	};

	// Chance of drawing the direction from each lobe. The four add up to one.
	struct LobeProbabilities
	{
		float DiffuseReflection;
		float DiffuseTransmission;
		// Straight through a thin wall or past what it does not cover.
		float ThinTransmission;
		// Reflection, and on the boundary of a solid refraction as well: the sampled microfacet chooses between them.
		float Specular;
	};

	// Each lobe is drawn by its share of the light that leaves toward the viewer. The specular share follows Fresnel at
	// the view angle, which keeps the specular throughput F / chance near one at grazing angles, where F0 would
	// understate it (the lobe weights of Falcor's FalcorBSDF).
	LobeProbabilities ResolveLobeProbabilities(PathSurface surface, float NoV)
	{
		const SurfaceMaterial material = surface.Material;
		const float3 reflected = Fresnel(material, NoV);
		const float3 refracted = material.bRefractive ? (1.0f - reflected) * material.SpecularTransmissionAlbedo() : 0.0f.xxx;
		const bool bPassesStraight = !material.bRefractive && !surface.bBlendedOverBackground;
		LobeProbabilities probabilities;
		probabilities.DiffuseReflection = material.Opacity * CommonColor::LuminanceRec709(material.DiffuseAlbedo());
		probabilities.DiffuseTransmission = material.Opacity * CommonColor::LuminanceRec709(material.DiffuseTransmissionAlbedo());
		probabilities.ThinTransmission = bPassesStraight ? CommonColor::LuminanceRec709(StraightTransmittance(material, NoV)) : 0.0f;
		probabilities.Specular = material.Opacity * CommonColor::LuminanceRec709(reflected + refracted);

		const float totalWeight = probabilities.DiffuseReflection + probabilities.DiffuseTransmission + probabilities.ThinTransmission + probabilities.Specular;
		if (totalWeight <= 0.0f)
		{
			const LobeProbabilities unlit = {0.5f, 0.0f, 0.0f, 0.5f};
			return unlit;
		}
		probabilities.DiffuseReflection /= totalWeight;
		probabilities.DiffuseTransmission /= totalWeight;
		probabilities.ThinTransmission /= totalWeight;
		probabilities.Specular /= totalWeight;
		return probabilities;
	}

	// Chance that a sampled microfacet reflects instead of refracts. Only the dielectric part of a solid refracts.
	float FacetReflectionChance(SurfaceMaterial material, float VoH)
	{
		return material.bRefractive ? lerp(DielectricInterface::Fresnel(VoH, material.Eta), 1.0f, material.Metallic) : 1.0f;
	}

	// Density over solid angle of a direction under all continuous lobes that reach its side of the surface.
	float MixturePdfW(PathSurface surface, float3 directionWorld, float alpha, LobeProbabilities probabilities)
	{
		// Radiance transport weights the BSDF by the shading cosine (Veach 1997, section 5.3). The geometric normal
		// only rejects directions that lie on different sides of the shaded and the real surface.
		const float NoL = dot(surface.NormalWorld, directionWorld);
		const float NoV = dot(surface.NormalWorld, surface.ViewDirectionWorld);
		const bool bThroughSurface = dot(surface.GeometricNormalWorld, directionWorld) <= 0.0f;
		if (NoV <= 0.0f || bThroughSurface != (NoL <= 0.0f))
		{
			return 0.0f;
		}
		if (bThroughSurface)
		{
			return probabilities.DiffuseTransmission * -NoL * INV_PI;
		}

		const BxDFContext context = BuildContext(surface.NormalWorld, surface.ViewDirectionWorld, directionWorld);
		const float specularPdfW = FacetReflectionChance(surface.Material, context.VoH) * Microfacet::VisibleNormalReflectionPdf(surface.NormalWorld, context.HalfVector, NoV, alpha);
		return probabilities.DiffuseReflection * NoL * INV_PI + probabilities.Specular * specularPdfW;
	}

	// The density with which Sample draws the direction, for a light sample that shares the light there with it.
	float PdfW(PathSurface surface, float3 directionWorld)
	{
		const float NoV = saturate(dot(surface.NormalWorld, surface.ViewDirectionWorld));
		const LobeProbabilities probabilities = ResolveLobeProbabilities(surface, NoV);
		const float alpha = surface.Material.Roughness * surface.Material.Roughness;
		return MixturePdfW(surface, directionWorld, alpha, probabilities);
	}

	// Weighs a direction drawn from any continuous lobe by the density of all: the one-sample model with the balance
	// heuristic (Veach 1997, section 9.2.4).
	DirectionSample WeighMixtureDirection(PathSurface surface, float3 directionWorld, float alpha, LobeProbabilities probabilities)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = directionWorld;
		result.PdfW = MixturePdfW(surface, directionWorld, alpha, probabilities);
		if (result.PdfW <= 0.0f)
		{
			return result;
		}

		const float NoL = dot(surface.NormalWorld, directionWorld);
		const float NoV = dot(surface.NormalWorld, surface.ViewDirectionWorld);
		const float cosineOverPdf = abs(NoL) / result.PdfW;
		if (NoL <= 0.0f)
		{
			result.DiffuseThroughput = EvaluateDiffuseTransmission(surface.Material, NoV) * cosineOverPdf;
			return result;
		}

		const BxDFContext context = BuildContext(surface.NormalWorld, surface.ViewDirectionWorld, directionWorld);
		const Lobes bsdf = Evaluate(surface.Material, context);
		result.DiffuseThroughput = (bsdf.Diffuse + bsdf.Subsurface) * cosineOverPdf;
		result.SpecularThroughput = bsdf.Specular * cosineOverPdf;
		return result;
	}

	// The normal of the microfacet the viewer sees. A smooth surface has only its own.
	float3 SampleFacetNormal(PathSurface surface, float alpha, float2 sample)
	{
		if (alpha == 0.0f)
		{
			return surface.NormalWorld;
		}

		const float3x3 basis = BuildOrthonormalBasis(surface.NormalWorld);
		const float3 localView = mul(basis, surface.ViewDirectionWorld);
		return mul(Microfacet::SampleVisibleNormal(localView, alpha, sample), basis);
	}

	// A mirror reflects along one direction, so its throughput is the Fresnel reflectance over the chance of choosing it.
	DirectionSample SampleMirror(PathSurface surface, float specularProbability)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = reflect(-surface.ViewDirectionWorld, surface.NormalWorld);
		const float NoV = dot(surface.ViewDirectionWorld, surface.NormalWorld);
		const float NgV = dot(surface.ViewDirectionWorld, surface.GeometricNormalWorld);
		const float NgL = dot(result.DirectionWorld, surface.GeometricNormalWorld);
		if (min(NoV, NgV) > 0.0f && NgL > 0.0f)
		{
			result.SpecularThroughput = surface.Material.Opacity * Fresnel(surface.Material, NoV) / specularProbability;
		}
		return result;
	}

	// Throughput of refraction about a sampled microfacet: masking of the refracted direction times the tint. The Fresnel
	// term cancels against the chance of not reflecting (Walter et al. 2007, "Microfacet Models for Refraction through
	// Rough Surfaces", sections 5.2 and 5.3; RTXPT, SpecularReflectionTransmissionMicrofacet). Radiance also scales with
	// the square of eta, which is left out: what one crossing gains the other loses (PBRT-v4 9.5.2).
	DirectionSample SampleRefraction(PathSurface surface, float alpha, float3 facetNormal, float specularProbability)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = refract(-surface.ViewDirectionWorld, facetNormal, surface.Material.Eta);
		const float NoL = -dot(surface.NormalWorld, result.DirectionWorld);
		const float NgL = -dot(surface.GeometricNormalWorld, result.DirectionWorld);
		if (min(NoL, NgL) > 0.0f)
		{
			result.SpecularThroughput = surface.Material.SpecularTransmissionAlbedo()
				* (surface.Material.Opacity * Microfacet::Masking(NoL, alpha) / ((1.0f - surface.Material.Metallic) * specularProbability));
		}
		return result;
	}

	// The light behind a thin wall arrives along the view ray, so its share over the chance of choosing it is the
	// throughput.
	DirectionSample SampleThinTransmission(PathSurface surface, float NoV, float probability)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = -surface.ViewDirectionWorld;
		result.SpecularThroughput = StraightTransmittance(surface.Material, NoV) / probability;
		return result;
	}

	// Lobe sample: a uniform number that picks a microfacet's reflection below its reflectance and refraction above it.
	DirectionSample SampleSpecular(PathSurface surface, float alpha, float lobeSample, float2 directionSample, LobeProbabilities probabilities)
	{
		const float3 facetNormal = SampleFacetNormal(surface, alpha, directionSample);
		const float VoH = saturate(dot(surface.ViewDirectionWorld, facetNormal));
		const float reflectionChance = FacetReflectionChance(surface.Material, VoH);
		if (lobeSample >= reflectionChance && reflectionChance < 1.0f)
		{
			return SampleRefraction(surface, alpha, facetNormal, probabilities.Specular);
		}
		if (alpha == 0.0f)
		{
			return SampleMirror(surface, probabilities.Specular * reflectionChance);
		}
		const float3 directionWorld = normalize(reflect(-surface.ViewDirectionWorld, facetNormal));
		// A steep facet can reflect below the surface, where the lobe has no value.
		if (dot(surface.NormalWorld, directionWorld) <= 0.0f)
		{
			return (DirectionSample) 0;
		}
		return WeighMixtureDirection(surface, directionWorld, alpha, probabilities);
	}

	DirectionSample Sample(PathSurface surface, float lobeSample, float2 directionSample)
	{
		const float NoV = saturate(dot(surface.NormalWorld, surface.ViewDirectionWorld));
		const LobeProbabilities probabilities = ResolveLobeProbabilities(surface, NoV);
		const float diffuseProbability = probabilities.DiffuseReflection + probabilities.DiffuseTransmission;
		const float alpha = surface.Material.Roughness * surface.Material.Roughness;
		if (lobeSample < diffuseProbability)
		{
			const float3 lobeNormal = lobeSample < probabilities.DiffuseReflection ? surface.NormalWorld : -surface.NormalWorld;
			const float3 directionWorld = CommonSampling::SampleCosineHemisphereDirection(lobeNormal, directionSample);
			return WeighMixtureDirection(surface, directionWorld, alpha, probabilities);
		}

		const float specularStart = diffuseProbability + probabilities.ThinTransmission;
		if (lobeSample < specularStart)
		{
			return SampleThinTransmission(surface, NoV, probabilities.ThinTransmission);
		}

		const float specularSample = saturate((lobeSample - specularStart) / probabilities.Specular);
		DirectionSample result = SampleSpecular(surface, alpha, specularSample, directionSample, probabilities);
		result.bSpecularLobe = true;
		return result;
	}
}
