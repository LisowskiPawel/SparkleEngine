#pragma once

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/RayTracing/RayTracingHitSurface.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowVisibility.hlsli"

float3 ShadeRayTracingHitIncidentRadiance(RaytracingAccelerationStructure sceneTlas,
                                          RayTracingHitSurfaceData surface,
                                          float3 rayDirectionWorld,
                                          uint pathSampleIndex,
                                          uint bounceIndex,
                                          uint randomFrameIndex,
                                          bool bTraceShadows)
{
	float3 incidentRadiance = max(surface.EmissiveColor, 0.0f.xxx);
	const float3 viewDirWorld = normalize(-rayDirectionWorld);

	const SurfaceLighting::Surface lightingSurface =
	    {viewDirWorld, surface.NormalWorld, surface.BaseColor, surface.Roughness, surface.Metallic, surface.DielectricF0, surface.SubsurfaceColor, surface.SubsurfaceStrength, true, true, true};

	const uint sampleFrameIndex = randomFrameIndex + pathSampleIndex * 4099u;
	[unroll]
	for (uint type = LightSampling::LightTypeDirectional; type <= LightSampling::LightTypeRect; ++type)
	{
		// The light-kind order also assigns each kind its original random dimension.
		const uint dimensionTag = 10u + bounceIndex * 4u + type;
		const uint lightCount = DirectLightSampling::GetLightCount(type);
		[loop]
		for (uint index = 0u; index < lightCount; ++index)
		{
			const DirectLightSampling::LightId light = {type, index};
			const DirectLightSampling::LightCandidate candidate = {light, 1.0f};
			const float2 shapeSample = LightSampling::StableLightSample2D(surface.PositionWorld, index, dimensionTag, sampleFrameIndex);
			const LightSampling::DirectLightSample sample = DirectLightSampling::SampleDirectLight(candidate, surface.PositionWorld, shapeSample);
			if (!sample.bValid)
			{
				continue;
			}

			float visibility = 1.0f;
			if (bTraceShadows)
			{
				const bool bCastsShadow = DirectLightSampling::CastsShadow(light);
				visibility = TraceDirectLightSample(sceneTlas, surface.PositionWorld, surface.NormalWorld, sample, bCastsShadow).Visibility;
			}
			const SurfaceLighting::Contribution contribution = SurfaceLighting::EvaluateDirectLightSample(lightingSurface, sample, visibility);
			incidentRadiance += contribution.Diffuse + contribution.Specular + contribution.Subsurface;
		}
	}

	return max(incidentRadiance, 0.0f.xxx);
}
