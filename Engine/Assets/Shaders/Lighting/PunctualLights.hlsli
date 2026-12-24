#pragma once

namespace PunctualLights
{
	float ComputeRangeAttenuation(float distanceToLight, float range)
	{
		if (range <= 0.0f)
		{
			return 1.0f;
		}

		const float normalizedDistance = distanceToLight / range;
		const float normalizedDistance2 = normalizedDistance * normalizedDistance;
		const float smoothRange = saturate(1.0f - normalizedDistance2 * normalizedDistance2);
		return smoothRange * smoothRange;
	}

	float ComputePunctualAttenuation(float distanceToLight, float range, float3 distanceAttenuationCoefficients)
	{
		const float denominator = dot(distanceAttenuationCoefficients, float3(1.0f, distanceToLight, distanceToLight * distanceToLight));
		return ComputeRangeAttenuation(distanceToLight, range) / max(denominator, 1.0e-4f);
	}

	// Area sampling already applies inverse-square falloff through its solid-angle density.
	float ComputeAreaAttenuation(float distanceToLight, float range, float3 distanceAttenuationCoefficients)
	{
		return distanceToLight * distanceToLight * ComputePunctualAttenuation(distanceToLight, range, distanceAttenuationCoefficients);
	}

	float ComputeSpotAngularAttenuation(float3 lightToSurface, float3 spotDirection, float innerAngleCosine, float outerAngleCosine)
	{
		const float coneCosine = dot(normalize(lightToSurface), spotDirection);
		const float angularTransition = max(innerAngleCosine - outerAngleCosine, 0.0001f);
		const float angularAttenuation = saturate((coneCosine - outerAngleCosine) / angularTransition);
		return angularAttenuation * angularAttenuation;
	}
}
