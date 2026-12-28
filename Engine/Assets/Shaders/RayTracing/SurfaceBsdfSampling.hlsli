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
	};

	// Chance of drawing the direction from each lobe. The three add up to one.
	struct LobeProbabilities
	{
		float DiffuseReflection;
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
		const float3 diffuseAlbedo = material.DiffuseAlbedo();
		probabilities.DiffuseReflection = material.Opacity * CommonColor::LuminanceRec709(diffuseAlbedo);
		probabilities.ThinTransmission = 0.0f;
		if (bPassesStraight)
		{
			const float3 transmittance = StraightTransmittance(material, NoV);
			probabilities.ThinTransmission = CommonColor::LuminanceRec709(transmittance);
		}

		probabilities.Specular = material.Opacity * CommonColor::LuminanceRec709(reflected + refracted);

		const float totalWeight = probabilities.DiffuseReflection + probabilities.ThinTransmission + probabilities.Specular;
		const bool bNoLobeWeight = totalWeight <= 0.0f;
		if (bNoLobeWeight)
		{
			const LobeProbabilities unlit = {0.5f, 0.0f, 0.5f};
			return unlit;
		}

		probabilities.DiffuseReflection /= totalWeight;
		probabilities.ThinTransmission /= totalWeight;
		probabilities.Specular /= totalWeight;
		return probabilities;
	}

	// Chance that a sampled microfacet reflects instead of refracts. Only the dielectric part of a solid refracts.
	float FacetReflectionChance(SurfaceMaterial material, float VoH)
	{
		if (!material.bRefractive)
		{
			return 1.0f;
		}

		const float fresnel = DielectricInterface::Fresnel(VoH, material.RelativeIor);
		const float facetReflectionChance = lerp(fresnel, 1.0f, material.Metallic);
		return facetReflectionChance;
	}

	// Density over solid angle of a direction under all continuous lobes that reach its side of the surface.
	float MixturePdfW(PathSurface surface, float3 directionWorld, float alpha, LobeProbabilities probabilities)
	{
		// Radiance transport weights the BSDF by the shading cosine (Veach 1997, section 5.3). The geometric normal
		// only rejects directions that lie on different sides of the shaded and the real surface.
		const float NoL = dot(surface.WorldPixelNormal, directionWorld);
		const float NoV = dot(surface.WorldPixelNormal, surface.ViewDirectionWorld);
		const bool bThroughSurface = dot(surface.WorldGeometricNormal, directionWorld) <= 0.0f;
		const bool bInvalidHemisphere = NoV <= 0.0f || NoL <= 0.0f;
		if (bInvalidHemisphere)
		{
			return 0.0f;
		}

		if (bThroughSurface)
		{
			return 0.0f;
		}

		const BxDFContext context = BuildContext(surface.WorldPixelNormal, surface.ViewDirectionWorld, directionWorld);
		const float specularPdfW = FacetReflectionChance(surface.Material, context.VoH) * Microfacet::VisibleNormalReflectionPdf(surface.WorldPixelNormal, context.HalfVector, NoV, alpha);
		const float mixturePdfW = probabilities.DiffuseReflection * NoL * INV_PI + probabilities.Specular * specularPdfW;
		return mixturePdfW;
	}

	// Weighs a direction drawn from any continuous lobe by the density of all: the one-sample model with the balance
	// heuristic (Veach 1997, section 9.2.4).
	DirectionSample WeighMixtureDirection(PathSurface surface, float3 directionWorld, float alpha, LobeProbabilities probabilities)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = directionWorld;

		const float pdfW = MixturePdfW(surface, directionWorld, alpha, probabilities);
		const bool bInvalidPdf = pdfW <= 0.0f;
		if (bInvalidPdf)
		{
			return result;
		}

		const float NoL = dot(surface.WorldPixelNormal, directionWorld);
		const float cosineOverPdf = NoL / pdfW;

		const BxDFContext context = BuildContext(surface.WorldPixelNormal, surface.ViewDirectionWorld, directionWorld);
		const Lobes bsdf = Evaluate(surface.Material, context);
		result.DiffuseThroughput = (bsdf.Diffuse + bsdf.Subsurface) * cosineOverPdf;
		result.SpecularThroughput = bsdf.Specular * cosineOverPdf;
		return result;
	}

	// The normal of the microfacet the viewer sees. A smooth surface has only its own.
	float3 SampleFacetNormal(PathSurface surface, float alpha, float2 sample)
	{
		const bool bSmoothSurface = alpha == 0.0f;
		if (bSmoothSurface)
		{
			return surface.WorldPixelNormal;
		}

		const float3x3 basis = BuildOrthonormalBasis(surface.WorldPixelNormal);
		const float3 localView = mul(basis, surface.ViewDirectionWorld);
		const float3 localNormal = Microfacet::SampleVisibleNormal(localView, alpha, sample);
		const float3 facetNormal = mul(localNormal, basis);
		return facetNormal;
	}

	// A mirror reflects along one direction, so its throughput is the Fresnel reflectance over the chance of choosing it.
	DirectionSample SampleMirror(PathSurface surface, float specularProbability)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = reflect(-surface.ViewDirectionWorld, surface.WorldPixelNormal);

		const float NoV = dot(surface.ViewDirectionWorld, surface.WorldPixelNormal);
		const float NgV = dot(surface.ViewDirectionWorld, surface.WorldGeometricNormal);
		const float NgL = dot(result.DirectionWorld, surface.WorldGeometricNormal);
		const bool bValidReflection = min(NoV, NgV) > 0.0f && NgL > 0.0f;
		if (bValidReflection)
		{
			result.SpecularThroughput = surface.Material.Opacity * Fresnel(surface.Material, NoV) / specularProbability;
		}

		return result;
	}

	// Throughput of refraction about a sampled microfacet: masking of the refracted direction times the tint. The Fresnel
	// term cancels against the chance of not reflecting (Walter et al. 2007, "Microfacet Models for Refraction through
	// Rough Surfaces", sections 5.2 and 5.3). RTXPT BxDF.hlsli uses eval / pdf for rough transmission.
	// Sparkle omits the squared IOR ratio. It cancels only for paths ending in the starting medium.
	DirectionSample SampleRefraction(PathSurface surface, float alpha, float3 facetNormal, float specularProbability)
	{
		DirectionSample result = (DirectionSample) 0;
		result.DirectionWorld = refract(-surface.ViewDirectionWorld, facetNormal, surface.Material.RelativeIor);

		const float NoL = -dot(surface.WorldPixelNormal, result.DirectionWorld);
		const float NgL = -dot(surface.WorldGeometricNormal, result.DirectionWorld);
		const bool bAboveBothNormals = min(NoL, NgL) > 0.0f;
		if (bAboveBothNormals)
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
		const float viewDotHalf = dot(surface.ViewDirectionWorld, facetNormal);
		const float VoH = saturate(viewDotHalf);
		const float reflectionChance = FacetReflectionChance(surface.Material, VoH);
		const bool bSampleRefraction = lobeSample >= reflectionChance && reflectionChance < 1.0f;
		if (bSampleRefraction)
		{
			const DirectionSample resolvedSpecular = SampleRefraction(surface, alpha, facetNormal, probabilities.Specular);
			return resolvedSpecular;
		}

		const bool bSmoothSurface = alpha == 0.0f;
		if (bSmoothSurface)
		{
			const DirectionSample resolvedSpecular = SampleMirror(surface, probabilities.Specular * reflectionChance);
			return resolvedSpecular;
		}

		const float3 reflected = reflect(-surface.ViewDirectionWorld, facetNormal);
		const float3 directionWorld = normalize(reflected);
		// A steep facet can reflect below the surface, where the lobe has no value.
		const bool bBelowShadingSurface = dot(surface.WorldPixelNormal, directionWorld) <= 0.0f;
		if (bBelowShadingSurface)
		{
			const DirectionSample specular = (DirectionSample) 0;
			return specular;
		}

		const DirectionSample resolvedSpecular = WeighMixtureDirection(surface, directionWorld, alpha, probabilities);
		return resolvedSpecular;
	}

	DirectionSample Sample(PathSurface surface, float lobeSample, float2 directionSample)
	{
		const float normalDotView = dot(surface.WorldPixelNormal, surface.ViewDirectionWorld);
		const float NoV = saturate(normalDotView);
		const LobeProbabilities probabilities = ResolveLobeProbabilities(surface, NoV);
		const float alpha = surface.Material.Roughness * surface.Material.Roughness;

		const bool bSampleDiffuse = lobeSample < probabilities.DiffuseReflection;
		if (bSampleDiffuse)
		{
			const float3 directionWorld = CommonSampling::SampleCosineHemisphereDirection(surface.WorldPixelNormal, directionSample);
			const DirectionSample resolvedDirectionSample = WeighMixtureDirection(surface, directionWorld, alpha, probabilities);
			return resolvedDirectionSample;
		}

		const float specularStart = probabilities.DiffuseReflection + probabilities.ThinTransmission;
		const bool bSampleThinTransmission = lobeSample < specularStart;
		if (bSampleThinTransmission)
		{
			const DirectionSample resolvedDirectionSample = SampleThinTransmission(surface, NoV, probabilities.ThinTransmission);
			return resolvedDirectionSample;
		}

		const float specularSample = saturate((lobeSample - specularStart) / probabilities.Specular);
		DirectionSample result = SampleSpecular(surface, alpha, specularSample, directionSample, probabilities);
		result.bSpecularLobe = true;
		return result;
	}
}
