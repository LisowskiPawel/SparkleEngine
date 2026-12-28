// The light one sampled light point sends to the viewer from a surface, split by BSDF lobe.

#pragma once

#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/BRDF/SurfaceBsdf.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"

namespace SurfaceLighting
{
	// The smallest roughness an analytic light is reflected with. No scattered ray can hit such a light, so its highlight
	// exists only here, and the lobe of a mirror has no width to meet it with. The value is RTXPT's kMinRoughness
	// (BxDF.hlsli), below which RTXPT treats a surface as a mirror; the lobe is about as wide as the sun.
	static const float MinimumHighlightRoughness = 0.04f;

	// Shares SurfaceBsdf::Evaluate with path sampling, so a material scatters the same way in both. Only the highlight of
	// an analytic light has a minimum width.
	SurfaceBsdf::Lobes EvaluateDirectLightSample(PathSurface surface, LightSampling::DirectLightSample lightSample, float3 shadowVisibility, bool bPrimarySurface)
	{
		SurfaceBsdf::Lobes result = (SurfaceBsdf::Lobes) 0;
		const bool bLightBlocked = !lightSample.bValid || !any(shadowVisibility > 0.0f);
		if (bLightBlocked)
		{
			return result;
		}

		// RTXDI RAB_EvaluateBrdf rejects light behind the primitive before evaluating the shading frame.
		if (dot(surface.WorldGeometricNormal, lightSample.DirectionWorld) <= 0.0f)
		{
			return result;
		}

		const SurfaceBsdf::BxDFContext context = SurfaceBsdf::BuildContext(surface.WorldPixelNormal, surface.ViewDirectionWorld, lightSample.DirectionWorld);
		const bool bInvalidHemisphere = context.NoL <= 0.0f || context.NoV <= 0.0f;
		if (bInvalidHemisphere)
		{
			return result;
		}

		const float3 irradiance = lightSample.IncidentRadiance * shadowVisibility * (context.NoL / lightSample.PdfW);
		surface.Material.Roughness = max(surface.Material.Roughness, MinimumHighlightRoughness);
		result = SurfaceBsdf::Evaluate(surface.Material, context);
		result.Diffuse *= irradiance;
		result.Specular *= irradiance;
		result.Subsurface *= irradiance;

		if (bPrimarySurface)
		{
			result.Diffuse *= float(DirectLightingEvaluateDiffuse);
			result.Specular *= float(DirectLightingEvaluateSpecular);
			result.Subsurface *= float(DirectLightingEvaluateSubsurface);
		}

		return result;
	}
}
