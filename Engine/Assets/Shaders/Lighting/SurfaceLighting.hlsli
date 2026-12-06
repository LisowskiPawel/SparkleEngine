#ifndef SPARKLE_SURFACE_LIGHTING_HLSLI
#define SPARKLE_SURFACE_LIGHTING_HLSLI

#include "/Engine/BRDF/Diffuse.hlsli"
#include "/Engine/BRDF/Fresnel.hlsli"
#include "/Engine/BRDF/BxDFContext.hlsli"
#include "/Engine/BRDF/Specular.hlsli"
#include "/Engine/BRDF/Subsurface.hlsli"
#include "/Engine/Lighting/LightSampling.hlsli"

namespace SurfaceLighting
{
	struct Surface
	{
		float3 ViewDirWorld;
		float3 NormalWorld;
		float3 BaseColor;
		float Roughness;
		float Metallic;
		float DielectricF0;
		float3 SubsurfaceColor;
		float SubsurfaceStrength;
		bool bEvaluateDiffuse;
		bool bEvaluateSpecular;
		bool bEvaluateSubsurface;
	};

	struct Contribution
	{
		float3 Diffuse;
		float3 Specular;
		float3 Subsurface;
	};

	float3 BuildF0(float3 baseColor, float metallic, float dielectricF0)
	{
		return lerp(saturate(dielectricF0).xxx, saturate(baseColor), saturate(metallic));
	}

	Contribution EvaluateDirectLightSample(Surface surface, LightSampling::DirectLightSample lightSample, float shadowVisibility)
	{
		Contribution result = (Contribution)0;
		if (!lightSample.bValid || shadowVisibility <= 0.0f)
		{
			return result;
		}

		const float samplePdf = lightSample.PdfW * lightSample.LightSelectionPdf;
		if (samplePdf <= 0.0f)
		{
			return result;
		}

		const BRDF::BxDFContext context = BRDF::BuildBxDFContext(surface.NormalWorld, surface.ViewDirWorld, lightSample.DirectionWorld);
		if (context.NoL <= 0.0f || context.NoV <= 0.0f)
		{
			return result;
		}

		const float3 f0 = BuildF0(surface.BaseColor, surface.Metallic, surface.DielectricF0);
		const float3 fresnel = BRDF::Fresnel::Schlick(context.VoH, f0);
		const float3 diffuseWeight = (1.0f - fresnel) * (1.0f - surface.Metallic);
		const float subsurfaceWeight = saturate(surface.SubsurfaceStrength);
		const float3 radiance = lightSample.IncidentRadiance * shadowVisibility / samplePdf;
		const float3 incidentRadiance = radiance * context.NoL;

		if (surface.bEvaluateDiffuse)
		{
			result.Diffuse = BRDF::Diffuse::Lambert(surface.BaseColor) * diffuseWeight * (1.0f - subsurfaceWeight) * incidentRadiance;
		}
		if (surface.bEvaluateSpecular)
		{
			result.Specular = BRDF::Specular::GGX(context, surface.Roughness, fresnel) * incidentRadiance;
		}
		if (surface.bEvaluateSubsurface && subsurfaceWeight > 0.0f)
		{
			const float3 subsurface = BRDF::Subsurface::WrapLighting(surface.BaseColor, surface.SubsurfaceColor, context.NoL, subsurfaceWeight);
			result.Subsurface = subsurface * diffuseWeight * subsurfaceWeight * incidentRadiance;
		}

		return result;
	}
}

#endif
