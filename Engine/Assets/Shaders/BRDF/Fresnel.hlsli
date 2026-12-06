#pragma once

#include "/Engine/Common/Math.hlsli"

namespace BRDF
{
	namespace Fresnel
	{
		float3 Schlick(float VoH, float3 F0)
		{
			return F0 + (1.0f - F0) * Pow5(1.0f - VoH);
		}

		float3 SchlickRoughness(float NoV, float3 F0, float roughness)
		{
			const float3 grazingReflectance = max((1.0f - roughness).xxx, F0);
			return F0 + (grazingReflectance - F0) * Pow5(1.0f - NoV);
		}
	}
}
