#pragma once

namespace BRDF
{
	namespace Occlusion
	{
		float3 MultibounceAO_Jimenez(float ao, float3 albedo)
		{
			const float3 a = 2.0404f * albedo - 0.3324f;
			const float3 b = -4.7951f * albedo + 0.6417f;
			const float3 c = 2.7552f * albedo + 0.6903f;
			return max(ao.xxx, ((ao * a + b) * ao + c) * ao);
		}

		float SpecularOcclusion_Lagarde(float NoV, float ao)
		{
			const float visibility = NoV + ao;
			return saturate(visibility * visibility - 1.0f + ao);
		}

		float SpecularOcclusion_LagardeApprox(float NoV, float ao, float roughness)
		{
			const float exponent = exp2(-16.0f * roughness - 1.0f);
			const float visibility = pow(NoV + ao, exponent);
			return saturate(visibility - 1.0f + ao);
		}
	}
}
