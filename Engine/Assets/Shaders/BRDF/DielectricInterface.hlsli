// The boundary between two dielectrics: the share of the light it reflects. What is not reflected refracts.

#pragma once

// Eta is the index of refraction on the side of the incident light over the index on the other side.
namespace DielectricInterface
{
	// Index of refraction against air, the inverse of F0 = ((n - 1) / (n + 1))^2 (glTF KHR_materials_ior).
	float IndexOfRefraction(float F0)
	{
		const float amplitude = sqrt(F0);
		const float indexOfRefraction = (1.0f + amplitude) / (1.0f - amplitude);
		return indexOfRefraction;
	}

	// NVIDIA RTXPT 303b408ab8, Fresnel.hlsli (evalFresnelDielectric) and AMD RadeonProRender-Baikal
	// 2d5a5d0eb2, bxdf.cl (FresnelDielectric). Callers orient the normal toward the incident ray.
	float Fresnel(float cosIncident, float eta)
	{
		const float sinTransmitted2 = eta * eta * (1.0f - cosIncident * cosIncident);
		const bool bTotalInternalReflection = sinTransmitted2 >= 1.0f;
		if (bTotalInternalReflection)
		{
			return 1.0f;
		}

		const float cosTransmitted = sqrt(1.0f - sinTransmitted2);
		const float perpendicular = (eta * cosIncident - cosTransmitted) / (eta * cosIncident + cosTransmitted);
		const float parallel = (eta * cosTransmitted - cosIncident) / (eta * cosTransmitted + cosIncident);
		const float fresnel = 0.5f * (perpendicular * perpendicular + parallel * parallel);
		return fresnel;
	}
}
