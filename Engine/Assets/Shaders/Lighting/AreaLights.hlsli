#pragma once

#include "/Engine/Resources/LightGpuData.hlsli"
#include "/Engine/Common/Constants.hlsli"
#include "/Engine/Common/Sampling.hlsli"
#include "/Engine/Lighting/LightSampling.hlsli"
#include "/Engine/Lighting/PunctualLights.hlsli"

namespace AreaLights
{
	static const float MinimumEmitterRadius = 1.0e-4f;

	LightSampling::DirectLightSample SampleDirectionalLight(uint lightIndex, float2 sample)
	{
		const DirectionalLightGpuData light = DirectionalLights[lightIndex];
		const float3 centerDirectionWorld = normalize(-light.Direction);
		const float3 illuminance = LightSampling::PhotometricRgbToRadiometric(light.Color, light.Illuminance);
		const float cosHalfAngle = cos(light.AngularSizeRadians * 0.5f);
		const float projectedSolidAngle = PI * (1.0f - cosHalfAngle * cosHalfAngle);

		if (projectedSolidAngle <= 1.0e-6f)
		{
			return LightSampling::PunctualDirectLightSample(centerDirectionWorld, illuminance, FLT_MAX, true, light.CastShadow);
		}

		const float3 sampledDirectionWorld = CommonSampling::SampleConeDirection(centerDirectionWorld, cosHalfAngle, sample);
		const float3 incidentRadiance = illuminance / projectedSolidAngle;
		LightSampling::DirectLightSample result = LightSampling::PunctualDirectLightSample(sampledDirectionWorld, incidentRadiance, FLT_MAX, true, light.CastShadow);
		result.PdfW = rcp(TWO_PI * (1.0f - cosHalfAngle));
		return result;
	}

	LightSampling::DirectLightSample SamplePointLight(float3 positionWorld, uint lightIndex, float2 sample)
	{
		const PointLightGpuData light = PointLights[lightIndex];
		const float3 intensity = LightSampling::PhotometricRgbToRadiometric(light.Color, light.LuminousIntensity);

		if (light.Radius <= MinimumEmitterRadius)
		{
			const float distanceToLight = distance(light.Position, positionWorld);
			const float attenuation = PunctualLights::ComputePunctualAttenuation(distanceToLight, light.Range, light.DistanceAttenuationCoefficients);
			return LightSampling::PunctualDirectLightSample(light.Position - positionWorld, intensity * attenuation, distanceToLight, false, light.CastShadow);
		}

		// Sampling the cone the sphere subtends keeps every sample on the visible cap, where radiance is constant.
		const float3 surfaceToCenter = light.Position - positionWorld;
		const float centerDistance2 = dot(surfaceToCenter, surfaceToCenter);
		const float radius2 = light.Radius * light.Radius;
		if (centerDistance2 <= radius2)
		{
			return (LightSampling::DirectLightSample) 0;
		}

		const float sinHalfAngle2 = radius2 / centerDistance2;
		const float cosHalfAngle = sqrt(1.0f - sinHalfAngle2);
		const float3 directionWorld = CommonSampling::SampleConeDirection(surfaceToCenter, cosHalfAngle, sample);
		const float axisDistance = dot(directionWorld, surfaceToCenter);
		const float chordHalfLength = sqrt(max(radius2 - (centerDistance2 - axisDistance * axisDistance), 0.0f));
		const float distanceToLight = axisDistance - chordHalfLength;
		const float attenuation = PunctualLights::ComputeAreaAttenuation(distanceToLight, light.Range, light.DistanceAttenuationCoefficients);
		const float3 emittedRadiance = intensity * attenuation / (PI * radius2);
		// sin^2 / (1 + cos) is 1 - cos without the cancellation a distant sphere causes.
		const float solidAngle = TWO_PI * sinHalfAngle2 / (1.0f + cosHalfAngle);
		const bool bEmitting = any(emittedRadiance > 0.0f.xxx);
		const LightSampling::DirectLightSample result = {bEmitting, directionWorld, distanceToLight, emittedRadiance, rcp(solidAngle), false, light.CastShadow != 0u};
		return result;
	}

	LightSampling::DirectLightSample SampleSpotLight(float3 positionWorld, uint lightIndex, float2 sample)
	{
		const SpotLightGpuData light = SpotLights[lightIndex];
		const float3 lightDirectionWorld = normalize(light.Direction);
		const bool bPunctual = light.Radius <= MinimumEmitterRadius;
		const float3 samplePositionWorld = bPunctual ? light.Position : CommonSampling::SampleDiskPoint(light.Position, lightDirectionWorld, light.Radius, sample);
		const float3 lightToSurface = positionWorld - samplePositionWorld;
		const float distanceToLight = length(lightToSurface);
		const float angularAttenuation = PunctualLights::ComputeSpotAngularAttenuation(lightToSurface, lightDirectionWorld, light.InnerAngleCosine, light.OuterAngleCosine);
		const float3 intensity = LightSampling::PhotometricRgbToRadiometric(light.Color, light.LuminousIntensity) * angularAttenuation;

		if (bPunctual)
		{
			const float attenuation = PunctualLights::ComputePunctualAttenuation(distanceToLight, light.Range, light.DistanceAttenuationCoefficients);
			return LightSampling::PunctualDirectLightSample(-lightToSurface, intensity * attenuation, distanceToLight, false, light.CastShadow);
		}

		const float diskArea = PI * light.Radius * light.Radius;
		const float attenuation = PunctualLights::ComputeAreaAttenuation(distanceToLight, light.Range, light.DistanceAttenuationCoefficients);
		return LightSampling::AreaDirectLightSample(positionWorld, samplePositionWorld, lightDirectionWorld, intensity * attenuation / diskArea, rcp(diskArea), light.CastShadow);
	}

	LightSampling::DirectLightSample SampleRectLight(float3 positionWorld, uint lightIndex, float2 sample)
	{
		const RectLightGpuData light = RectLights[lightIndex];
		const float3 normalWorld = normalize(light.Direction);
		const float3 tangentWorld = normalize(light.Tangent - normalWorld * dot(light.Tangent, normalWorld));
		const float3 bitangentWorld = cross(normalWorld, tangentWorld);
		const float2 offset = (sample - 0.5f) * float2(light.Width, light.Height);
		const float3 samplePositionWorld = light.Position + tangentWorld * offset.x + bitangentWorld * offset.y;
		const float3 emittedRadiance = LightSampling::PhotometricRgbToRadiometric(light.Color, light.Luminance);
		return LightSampling::AreaDirectLightSample(positionWorld, samplePositionWorld, normalWorld, emittedRadiance, rcp(light.Width * light.Height), light.CastShadow);
	}
}
