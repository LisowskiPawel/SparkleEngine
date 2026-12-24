#pragma once

#include "/Engine/Lighting/DirectLightSampling.hlsli"
#include "/Engine/Lighting/SurfaceLighting.hlsli"
#include "/Engine/RayTracing/RayTracingHitSurface.hlsli"
#include "/Engine/RayTracing/Shadows/RayTracedShadowTrace.hlsli"

float3 ShadeRayTracingHitIncidentRadiance(RayTracingHitSurfaceData surface, float3 rayDirectionWorld, uint pathSampleIndex, uint bounceIndex, uint randomFrameIndex)
{
	float3 incidentRadiance = surface.Surface.Emissive;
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
			const float2 shapeSample = LightSampling::StableLightSample2D(surface.PositionWorld, index, dimensionTag, sampleFrameIndex);
			const LightSampling::DirectLightSample sample = DirectLightSampling::SampleDirectLight(light, surface.PositionWorld, shapeSample);
			float visibility = 1.0f;
			if (sample.bValid && RestirIndirectTraceSecondaryShadows != 0u)
			{
				visibility = TraceDirectLightVisibility(SceneTlas, surface.PositionWorld, surface.NormalWorld, sample);
			}

			const SurfaceLighting::Contribution contribution = SurfaceLighting::EvaluateDirectLightSample(surface.Surface.Material, surface.NormalWorld, -rayDirectionWorld, sample, visibility);
			incidentRadiance += contribution.Diffuse + contribution.Specular + contribution.Subsurface;
		}
	}
	return incidentRadiance;
}
