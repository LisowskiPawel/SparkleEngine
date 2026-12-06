#ifndef SPARKLE_RAY_TRACING_PATH_BSDF_HLSLI
#define SPARKLE_RAY_TRACING_PATH_BSDF_HLSLI

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/BRDF/Diffuse.hlsli"
#include "/Engine/BRDF/Fresnel.hlsli"
#include "/Engine/BRDF/Distribution.hlsli"
#include "/Engine/Common/Sampling.hlsli"
#include "/Engine/RayTracing/PathSurface.hlsli"
#include "/Engine/RayTracing/RayTracingPathSample.hlsli"

namespace PathBsdf
{
	struct LobeMasses
	{
		float Diffuse;
		float Specular;
		uint Count;
		bool bSpecularDelta;
	};

	struct Evaluation
	{
		float3 Diffuse;
		float3 Specular;
		float PdfW;
		float Cosine;
		bool bHasSupport;
	};

	LobeMasses BuildEqualLobeMasses(RayTracingPathSurface surface)
	{
		LobeMasses result = (LobeMasses)0;
		const float3 f0 = lerp(surface.DielectricF0.xxx, surface.BaseColor, surface.Metallic);
		const bool bDiffuse = any((1.0f - surface.Metallic) * surface.BaseColor > 0.0f);
		const bool bSpecular = any(f0 > 0.0f);
		result.Count = (bDiffuse ? 1u : 0u) + (bSpecular ? 1u : 0u);
		if (result.Count != 0u)
		{
			const float mass = rcp((float)result.Count);
			result.Diffuse = bDiffuse ? mass : 0.0f;
			result.Specular = bSpecular ? mass : 0.0f;
		}
		result.bSpecularDelta = surface.Roughness == 0.0f;
		return result;
	}

	float SmithG1(float noX, float alpha)
	{
		if (noX <= 0.0f)
		{
			return 0.0f;
		}

		const float noX2 = noX * noX;
		const float tanTheta2 = (1.0f - noX2) / noX2;
		return 2.0f / (1.0f + sqrt(1.0f + alpha * alpha * tanTheta2));
	}

	float ShadingNormalCorrection(RayTracingPathSurface surface, float3 directionWorld)
	{
		const float wiNs = dot(directionWorld, surface.NormalWorld);
		const float woNg = dot(surface.ViewDirWorld, surface.GeometricNormalWorld);
		const float wiNg = dot(directionWorld, surface.GeometricNormalWorld);
		const float woNs = dot(surface.ViewDirWorld, surface.NormalWorld);
		const float denominator = wiNg * woNs;
		return denominator != 0.0f ? abs((wiNs * woNg) / denominator) : 0.0f;
	}

	Evaluation EvaluateContinuous(RayTracingPathSurface surface, float3 directionWorld, LobeMasses masses, bool bEvaluateDiffuse, bool bEvaluateSpecular)
	{
		Evaluation result = (Evaluation)0;
		const float noL = dot(surface.NormalWorld, directionWorld);
		const float noV = dot(surface.NormalWorld, surface.ViewDirWorld);
		const float ngL = dot(surface.GeometricNormalWorld, directionWorld);
		if (noL <= 0.0f || noV <= 0.0f || ngL <= 0.0f || masses.Count == 0u)
		{
			return result;
		}

		const float3 halfVectorUnnormalized = directionWorld + surface.ViewDirWorld;
		const float halfVectorLength2 = dot(halfVectorUnnormalized, halfVectorUnnormalized);
		if (halfVectorLength2 <= 0.0f)
		{
			return result;
		}

		const float3 halfVector = halfVectorUnnormalized * rsqrt(halfVectorLength2);
		const float noH = dot(surface.NormalWorld, halfVector);
		const float voH = dot(surface.ViewDirWorld, halfVector);
		if (noH <= 0.0f || voH <= 0.0f)
		{
			return result;
		}

		const float3 f0 = lerp(surface.DielectricF0.xxx, surface.BaseColor, surface.Metallic);
		const float3 fresnel = BRDF::Fresnel::Schlick(voH, f0);

		float3 diffuse = 0.0f.xxx;
		if (bEvaluateDiffuse)
		{
			diffuse = (1.0f.xxx - fresnel) * (1.0f - surface.Metallic) * BRDF::Diffuse::Lambert(surface.BaseColor);
		}

		float3 specular = 0.0f.xxx;
		float specularPdfW = 0.0f;
		if (!masses.bSpecularDelta && masses.Specular > 0.0f)
		{
			const float alpha = surface.Roughness * surface.Roughness;
			const float distribution = BRDF::Distribution::GGX(surface.NormalWorld, halfVector, alpha);
			const float g1View = SmithG1(noV, alpha);
			if (bEvaluateSpecular)
			{
				const float geometry = g1View * SmithG1(noL, alpha);
				specular = fresnel * distribution * geometry / (4.0f * noL * noV);
			}
			specularPdfW = distribution * g1View / (4.0f * noV);
		}

		const float correction = ShadingNormalCorrection(surface, directionWorld);
		if (bEvaluateDiffuse)
		{
			result.Diffuse = diffuse * correction;
		}
		if (bEvaluateSpecular)
		{
			result.Specular = specular * correction;
		}
		result.PdfW = masses.Diffuse * noL * INV_PI + masses.Specular * specularPdfW;
		result.Cosine = ngL;
		result.bHasSupport = result.PdfW > 0.0f && any(result.Diffuse + result.Specular > 0.0f);

		return result;
	}

	float3 SampleGGXReflection(RayTracingPathSurface surface, float2 sample)
	{
		const CommonSampling::OrthonormalBasis basis = CommonSampling::BuildOrthonormalBasis(surface.NormalWorld);

		const float alpha = surface.Roughness * surface.Roughness;
		const float viewTangent = dot(surface.ViewDirWorld, basis.Tangent);
		const float viewBitangent = dot(surface.ViewDirWorld, basis.Bitangent);
		const float viewNormal = dot(surface.ViewDirWorld, surface.NormalWorld);
		const float3 localView = float3(viewTangent, viewBitangent, viewNormal);
		const float3 stretchedView = normalize(float3(alpha * localView.xy, localView.z));
		const float length2 = dot(stretchedView.xy, stretchedView.xy);
		const float3 orthogonalView = float3(-stretchedView.y, stretchedView.x, 0.0f);
		const float3 basis1 = length2 > 0.0f ? orthogonalView * rsqrt(length2) : float3(1.0f, 0.0f, 0.0f);
		const float3 basis2 = cross(stretchedView, basis1);

		const float radius = sqrt(sample.x);
		const float phi = TWO_PI * sample.y;
		const float diskX = radius * cos(phi);
		const float originalDiskY = radius * sin(phi);
		const float blend = 0.5f * (1.0f + stretchedView.z);
		const float diskY = (1.0f - blend) * sqrt(max(0.0f, 1.0f - diskX * diskX)) + blend * originalDiskY;
		const float projectedZ = sqrt(max(0.0f, 1.0f - diskX * diskX - diskY * diskY));
		const float3 visibleNormal = diskX * basis1 + diskY * basis2 + projectedZ * stretchedView;
		const float3 localHalfVector = normalize(float3(alpha * visibleNormal.xy, max(visibleNormal.z, 0.0f)));
		const float3 halfVectorWorld = basis.Tangent * localHalfVector.x + basis.Bitangent * localHalfVector.y + surface.NormalWorld * localHalfVector.z;

		const float3 halfVector = normalize(halfVectorWorld);
		return normalize(reflect(-surface.ViewDirWorld, halfVector));
	}

	PathSample::DirectionSample SampleMirror(RayTracingPathSurface surface, float specularMass, bool bEvaluateSpecular)
	{
		PathSample::DirectionSample result = (PathSample::DirectionSample)0;
		result.DirectionWorld = normalize(reflect(-surface.ViewDirWorld, surface.NormalWorld));
		const bool bSpecularMassUsable = !(specularMass <= 0.0f);
		const bool bViewAboveShadingSurface = bSpecularMassUsable && !(dot(surface.ViewDirWorld, surface.NormalWorld) <= 0.0f);
		const bool bViewAboveGeometricSurface = bViewAboveShadingSurface && !(dot(surface.ViewDirWorld, surface.GeometricNormalWorld) <= 0.0f);
		const bool bSampleAboveGeometricSurface = bViewAboveGeometricSurface && !(dot(result.DirectionWorld, surface.GeometricNormalWorld) <= 0.0f);

		if (!bSampleAboveGeometricSurface)
		{
			return result;
		}

		if (bEvaluateSpecular)
		{
			const float3 f0 = lerp(surface.DielectricF0.xxx, surface.BaseColor, surface.Metallic);
			const float cosine = abs(dot(surface.ViewDirWorld, surface.NormalWorld));
			const float correction = ShadingNormalCorrection(surface, result.DirectionWorld);
			result.SpecularThroughput = BRDF::Fresnel::Schlick(cosine, f0) * correction / specularMass;
		}
		result.bDelta = true;
		result.bHasSupport = any(result.SpecularThroughput > 0.0f);
		return result;
	}

	PathSample::DirectionSample BuildContinuousSample(RayTracingPathSurface surface, float3 directionWorld, LobeMasses masses, bool bEvaluateDiffuse, bool bEvaluateSpecular)
	{
		PathSample::DirectionSample result = (PathSample::DirectionSample)0;
		result.DirectionWorld = directionWorld;

		const Evaluation evaluation = EvaluateContinuous(surface, result.DirectionWorld, masses, bEvaluateDiffuse, bEvaluateSpecular);
		result.PdfW = evaluation.PdfW;
		if (evaluation.bHasSupport)
		{
			const float sampleWeight = evaluation.Cosine / evaluation.PdfW;
			if (bEvaluateDiffuse)
			{
				result.DiffuseThroughput = evaluation.Diffuse * sampleWeight;
			}
			if (bEvaluateSpecular)
			{
				result.SpecularThroughput = evaluation.Specular * sampleWeight;
			}
		}
		result.bDelta = false;
		result.bHasSupport = evaluation.bHasSupport;
		return result;
	}

	PathSample::DirectionSample Sample(RayTracingPathSurface surface, LobeMasses masses, uint selectedLobe, float2 sample, bool bEvaluateDiffuse, bool bEvaluateSpecular)
	{
		if (selectedLobe != PathSample::LobeDiffuse && masses.bSpecularDelta)
		{
			return SampleMirror(surface, masses.Specular, bEvaluateSpecular);
		}

		float3 directionWorld;
		if (selectedLobe == PathSample::LobeDiffuse)
		{
			directionWorld = CommonSampling::SampleCosineHemisphereDirection(surface.NormalWorld, sample);
		}
		else
		{
			directionWorld = SampleGGXReflection(surface, sample);
		}

		return BuildContinuousSample(surface, directionWorld, masses, bEvaluateDiffuse, bEvaluateSpecular);
	}

}

#endif
