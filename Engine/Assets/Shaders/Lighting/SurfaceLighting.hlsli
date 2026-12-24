#pragma once

#include "/Engine/BRDF/Diffuse.hlsli"
#include "/Engine/BRDF/Fresnel.hlsli"
#include "/Engine/BRDF/BxDFContext.hlsli"
#include "/Engine/BRDF/Specular.hlsli"
#include "/Engine/BRDF/Subsurface.hlsli"
#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/Material/SurfaceMaterial.hlsli"

namespace SurfaceLighting
{
	struct Contribution
	{
		float3 Diffuse;
		float3 Specular;
		float3 Subsurface;
	};

	// BSDF value of each lobe before the incident cosine. Direct lighting and path sampling share it, so one
	// material scatters the same way in both estimators.
	Contribution EvaluateBsdf(SurfaceMaterial material, BRDF::BxDFContext context)
	{
		const float3 fresnel = BRDF::Fresnel::Schlick(context.VoH, material.SpecularF0());
		const float3 diffuseWeight = (1.0f - fresnel) * (1.0f - material.Metallic);
		const float subsurfaceWeight = material.SubsurfaceStrength;
		const float3 subsurface = BRDF::Subsurface::WrapLighting(material.BaseColor, material.SubsurfaceColor, context.NoL, subsurfaceWeight);

		Contribution bsdf;
		bsdf.Diffuse = BRDF::Diffuse::Lambert(material.BaseColor) * diffuseWeight * (1.0f - subsurfaceWeight);
		bsdf.Specular = BRDF::Specular::GGX(context, material.Roughness, fresnel);
		bsdf.Subsurface = subsurface * diffuseWeight * subsurfaceWeight;
		return bsdf;
	}

	Contribution EvaluateDirectLightSample(SurfaceMaterial material, float3 normalWorld, float3 viewDirectionWorld, LightSampling::DirectLightSample lightSample, float shadowVisibility)
	{
		Contribution result = (Contribution) 0;
		if (!lightSample.bValid || shadowVisibility <= 0.0f)
		{
			return result;
		}

		const BRDF::BxDFContext context = BRDF::BuildBxDFContext(normalWorld, viewDirectionWorld, lightSample.DirectionWorld);
		if (context.NoL <= 0.0f || context.NoV <= 0.0f)
		{
			return result;
		}

		const float3 irradiance = lightSample.IncidentRadiance * (shadowVisibility * context.NoL / lightSample.PdfW);
		result = EvaluateBsdf(material, context);
		result.Diffuse *= irradiance;
		result.Specular *= irradiance;
		result.Subsurface *= irradiance;
		return result;
	}
}
