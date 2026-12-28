// The analytic light kinds: how each one's shape, falloff and photometric intensity become a light sample.

#pragma once

#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Sampling.hlsli"
#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/Resources/LightGpuData.hlsli"

namespace AnalyticLights
{
	static const float MinimumEmitterRadius = 1.0e-4f;

	// Smooth window that ends a light at its range (Karis 2013, "Real Shading in Unreal Engine 4", lighting model:
	// saturate(1 - (d / r)^4)^2). KHR_lights_punctual recommends the same window without the square.
	float ComputeRangeAttenuation(float distanceToLight, float range)
	{
		const bool bNonPositiveRange = range <= 0.0f;
		if (bNonPositiveRange)
		{
			return 1.0f;
		}

		const float normalizedDistance = distanceToLight / range;
		const float normalizedDistance2 = normalizedDistance * normalizedDistance;
		const float smoothRange = saturate(1.0f - normalizedDistance2 * normalizedDistance2);
		const float rangeAttenuation = smoothRange * smoothRange;
		return rangeAttenuation;
	}

	// Inverse-square falloff of a light without extent, limited where the surface touches the light.
	float ComputePunctualAttenuation(float distanceToLight, float range)
	{
		const float punctualAttenuation = ComputeRangeAttenuation(distanceToLight, range) / max(distanceToLight * distanceToLight, 1.0e-4f);
		return punctualAttenuation;
	}

	// KHR_lights_punctual, "Inner and Outer Cone Angles".
	float ComputeSpotAngularAttenuation(float3 lightToSurface, float3 worldSpotDirection, float innerAngleCosine, float outerAngleCosine)
	{
		const float3 worldLightDirection = normalize(lightToSurface);
		const float coneCosine = dot(worldLightDirection, worldSpotDirection);
		const float angularTransition = max(innerAngleCosine - outerAngleCosine, 0.0001f);
		const float angularAttenuation = saturate((coneCosine - outerAngleCosine) / angularTransition);
		const float spotAngularAttenuation = angularAttenuation * angularAttenuation;
		return spotAngularAttenuation;
	}

	// The light's disk has constant radiance E / (pi sin^2), which integrates to illuminance E on a facing surface.
	LightSampling::DirectLightSample SampleDirectionalLight(uint lightIndex, float2 sample)
	{
		const DirectionalLightGpuData light = DirectionalLights[lightIndex];
		const float3 worldCenterDirection = normalize(-light.WorldDirection);
		const float3 illuminance = LightSampling::PhotometricRgbToRadiometric(light.Color, light.Illuminance);
		const float cosHalfAngle = cos(light.AngularSizeRadians * 0.5f);
		const float projectedSolidAngle = PI * (1.0f - cosHalfAngle * cosHalfAngle);

		const bool bNegligibleSolidAngle = projectedSolidAngle <= 1.0e-6f;
		if (bNegligibleSolidAngle)
		{
			const LightSampling::DirectLightSample directionalLight = LightSampling::PunctualDirectLightSample(worldCenterDirection, illuminance, FLT_MAX, true, light.CastShadow);
			return directionalLight;
		}

		const float3 sampledWorldDirection = CommonSampling::SampleConeDirection(worldCenterDirection, cosHalfAngle, sample);
		const float3 radiance = illuminance / projectedSolidAngle;
		const float pdfW = rcp(TWO_PI * (1.0f - cosHalfAngle));
		const LightSampling::DirectLightSample result = {any(radiance > 0.0f.xxx), sampledWorldDirection, FLT_MAX, radiance, pdfW, true, light.CastShadow != 0u};
		return result;
	}

	LightSampling::DirectLightSample SamplePointLight(float3 worldPosition, uint lightIndex, float2 sample)
	{
		const PointLightGpuData light = PointLights[lightIndex];
		const float3 intensity = LightSampling::PhotometricRgbToRadiometric(light.Color, light.LuminousIntensity);
		const float3 surfaceToCenter = light.WorldPosition - worldPosition;
		const float centerDistance2 = dot(surfaceToCenter, surfaceToCenter);
		const float radius2 = light.Radius * light.Radius;

		const bool bPointEmitter = light.Radius <= MinimumEmitterRadius;
		if (bPointEmitter)
		{
			const float distanceToLight = sqrt(centerDistance2);
			const float attenuation = ComputePunctualAttenuation(distanceToLight, light.Range);
			const LightSampling::DirectLightSample resolvedPointLight = LightSampling::PunctualDirectLightSample(surfaceToCenter, intensity * attenuation, distanceToLight, false, light.CastShadow);
			return resolvedPointLight;
		}

		const bool bCenterDistance2AtOrBelowLimit = centerDistance2 <= radius2;
		if (bCenterDistance2AtOrBelowLimit)
		{
			const LightSampling::DirectLightSample pointLight = (LightSampling::DirectLightSample) 0;
			return pointLight;
		}

		// Sampling the cone the sphere subtends keeps every sample on the visible cap (PBRT-v4 6.2.4). A sphere of
		// luminous intensity I has radiance I / (pi r^2).
		const float sinHalfAngle2 = radius2 / centerDistance2;
		const float cosHalfAngle = sqrt(1.0f - sinHalfAngle2);
		const float3 worldDirection = CommonSampling::SampleConeDirection(surfaceToCenter, cosHalfAngle, sample);
		const float axisDistance = dot(worldDirection, surfaceToCenter);
		const float chordHalfLengthSquared = max(radius2 - (centerDistance2 - axisDistance * axisDistance), 0.0f);
		const float chordHalfLength = sqrt(chordHalfLengthSquared);
		const float distanceToLight = axisDistance - chordHalfLength;

		// The solid angle the samples cover already carries the inverse square.
		const float attenuation = ComputeRangeAttenuation(distanceToLight, light.Range);
		const float3 emittedRadiance = intensity * attenuation / (PI * radius2);

		// sin^2 / (1 + cos) is 1 - cos without the cancellation a distant sphere causes.
		const float solidAngle = TWO_PI * sinHalfAngle2 / (1.0f + cosHalfAngle);
		const bool bEmitting = any(emittedRadiance > 0.0f.xxx);
		const LightSampling::DirectLightSample result = {bEmitting, worldDirection, distanceToLight, emittedRadiance, rcp(solidAngle), false, light.CastShadow != 0u};
		return result;
	}

	// A spot with a radius is a one-sided disk of radiance I / area, so it also falls off with the emitter cosine.
	LightSampling::DirectLightSample SampleSpotLight(float3 worldPosition, uint lightIndex, float2 sample)
	{
		const SpotLightGpuData light = SpotLights[lightIndex];
		const float3 worldLightDirection = normalize(light.WorldDirection);
		const bool bPunctual = light.Radius <= MinimumEmitterRadius;
		const float3 worldSamplePosition = bPunctual ? light.WorldPosition : CommonSampling::SampleDiskPoint(light.WorldPosition, worldLightDirection, light.Radius, sample);
		const float3 lightToSurface = worldPosition - worldSamplePosition;
		const float distanceToLight = length(lightToSurface);

		const float angularAttenuation = ComputeSpotAngularAttenuation(lightToSurface, worldLightDirection, light.InnerAngleCosine, light.OuterAngleCosine);
		const float3 intensity = LightSampling::PhotometricRgbToRadiometric(light.Color, light.LuminousIntensity) * angularAttenuation;

		if (bPunctual)
		{
			const float attenuation = ComputePunctualAttenuation(distanceToLight, light.Range);
			const LightSampling::DirectLightSample spotLight = LightSampling::PunctualDirectLightSample(-lightToSurface, intensity * attenuation, distanceToLight, false, light.CastShadow);
			return spotLight;
		}

		const float diskArea = PI * light.Radius * light.Radius;
		const float attenuation = ComputeRangeAttenuation(distanceToLight, light.Range);
		const float diskPdf = rcp(diskArea);
		const LightSampling::DirectLightSample
			spotLight = LightSampling::AreaDirectLightSample(worldPosition, worldSamplePosition, worldLightDirection, intensity * attenuation / diskArea, diskPdf, light.CastShadow);
		return spotLight;
	}

	LightSampling::DirectLightSample SampleRectLight(float3 worldPosition, uint lightIndex, float2 sample)
	{
		const RectLightGpuData light = RectLights[lightIndex];
		const float3 worldEmitterNormal = normalize(light.WorldDirection);
		const float3 worldTangent = normalize(light.WorldTangent - worldEmitterNormal * dot(light.WorldTangent, worldEmitterNormal));
		const float3 worldBitangent = cross(worldEmitterNormal, worldTangent);

		const float2 offset = (sample - 0.5f) * float2(light.Width, light.Height);
		const float3 worldSamplePosition = light.WorldPosition + worldTangent * offset.x + worldBitangent * offset.y;

		const float3 emittedRadiance = LightSampling::PhotometricRgbToRadiometric(light.Color, light.Luminance);
		const float rectanglePdf = rcp(light.Width * light.Height);
		const LightSampling::DirectLightSample
			rectLight = LightSampling::AreaDirectLightSample(worldPosition, worldSamplePosition, worldEmitterNormal, emittedRadiance, rectanglePdf, light.CastShadow);
		return rectLight;
	}
}
